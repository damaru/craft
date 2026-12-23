// llm_train_cuda.cu: CUDA GPT-2 fp32 training backend for examples/tensor.
//
// Loads the same GPT-2 version-3 checkpoint and llm.c token shard format as
// llm-train.craft, trains with cuBLAS matmuls + custom CUDA forward/backward
// kernels + AdamW, and writes a version-3 checkpoint back.
//
// Exposed through a small C ABI for llm-train-cuda.craft.

#include <cuda_runtime.h>
#include <cublas_v2.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

struct Config {
    size_t maxT, V, L, NH, C, Vp;
};

#define CK_CUDA(x) do { cudaError_t _e = (x); if (_e != cudaSuccess) { \
    fprintf(stderr, "cuda error %s:%d: %s\n", __FILE__, __LINE__, cudaGetErrorString(_e)); return -1; } } while (0)
#define CK_CUBLAS(x) do { cublasStatus_t _s = (x); if (_s != CUBLAS_STATUS_SUCCESS) { \
    fprintf(stderr, "cublas error %s:%d: %d\n", __FILE__, __LINE__, (int)_s); return -1; } } while (0)

static const int NUM_PARAM = 16;

static void param_sizes(const Config& c, size_t s[NUM_PARAM]) {
    size_t Vp = c.Vp, C = c.C, maxT = c.maxT, L = c.L;
    s[0] = Vp * C;                 // wte
    s[1] = maxT * C;               // wpe
    s[2] = L * C;                  // ln1w
    s[3] = L * C;                  // ln1b
    s[4] = L * (3 * C) * C;        // qkvw
    s[5] = L * (3 * C);            // qkvb
    s[6] = L * C * C;              // attprojw
    s[7] = L * C;                  // attprojb
    s[8] = L * C;                  // ln2w
    s[9] = L * C;                  // ln2b
    s[10] = L * (4 * C) * C;       // fcw
    s[11] = L * (4 * C);           // fcb
    s[12] = L * C * (4 * C);       // fcprojw
    s[13] = L * C;                 // fcprojb
    s[14] = C;                     // lnfw
    s[15] = C;                     // lnfb
}

struct Params {
    float *wte, *wpe, *ln1w, *ln1b, *qkvw, *qkvb, *attprojw, *attprojb;
    float *ln2w, *ln2b, *fcw, *fcb, *fcprojw, *fcprojb, *lnfw, *lnfb;
};

static Params map_params(float* base, const size_t s[NUM_PARAM], size_t* total_out) {
    Params p;
    size_t o = 0;
#define TAKE(f, idx) p.f = base + o; o += s[idx]
    TAKE(wte, 0); TAKE(wpe, 1); TAKE(ln1w, 2); TAKE(ln1b, 3);
    TAKE(qkvw, 4); TAKE(qkvb, 5); TAKE(attprojw, 6); TAKE(attprojb, 7);
    TAKE(ln2w, 8); TAKE(ln2b, 9); TAKE(fcw, 10); TAKE(fcb, 11);
    TAKE(fcprojw, 12); TAKE(fcprojb, 13); TAKE(lnfw, 14); TAKE(lnfb, 15);
#undef TAKE
    if (total_out) *total_out = o;
    return p;
}

struct Acts {
    float *encoded, *ln1, *ln1_mean, *ln1_rstd, *qkv, *atty, *att, *attproj;
    float *residual2, *ln2, *ln2_mean, *ln2_rstd, *fch, *fch_gelu, *fcproj;
    float *residual3, *lnf, *lnf_mean, *lnf_rstd, *logits, *probs, *losses;
    size_t total;
};

static Acts make_acts(float* b, const Config& c, int B, int T, bool with_logits) {
    Acts a;
    size_t BT = (size_t)B * T, C = c.C, L = c.L, NH = c.NH;
    size_t BTC = BT * C, BT3C = BT * 3 * C, BT4C = BT * 4 * C;
    size_t ATT = (size_t)B * NH * T * T;
    size_t o = 0;
#define TAKE(f, n) a.f = b ? (b + o) : nullptr; o += (n)
    TAKE(encoded, BTC);
    TAKE(ln1, L * BTC); TAKE(ln1_mean, L * BT); TAKE(ln1_rstd, L * BT);
    TAKE(qkv, L * BT3C); TAKE(atty, L * BTC); TAKE(att, L * ATT);
    TAKE(attproj, L * BTC); TAKE(residual2, L * BTC);
    TAKE(ln2, L * BTC); TAKE(ln2_mean, L * BT); TAKE(ln2_rstd, L * BT);
    TAKE(fch, L * BT4C); TAKE(fch_gelu, L * BT4C); TAKE(fcproj, L * BTC);
    TAKE(residual3, L * BTC);
    TAKE(lnf, BTC); TAKE(lnf_mean, BT); TAKE(lnf_rstd, BT);
    if (with_logits) {
        TAKE(logits, BT * c.Vp);
        TAKE(probs, BT * c.Vp);
        TAKE(losses, BT);
    } else {
        a.logits = a.probs = a.losses = nullptr;
    }
#undef TAKE
    a.total = o;
    return a;
}

struct GradActs {
    float *encoded, *ln1, *qkv, *atty, *attproj, *residual2, *ln2;
    float *fch, *fch_gelu, *fcproj, *residual3, *lnf, *logits;
    size_t total;
};

static GradActs make_gradacts(float* b, const Config& c, int B, int T) {
    GradActs a;
    size_t BT = (size_t)B * T, C = c.C, L = c.L;
    size_t BTC = BT * C, BT3C = BT * 3 * C, BT4C = BT * 4 * C;
    size_t o = 0;
#define TAKE(f, n) a.f = b ? (b + o) : nullptr; o += (n)
    TAKE(encoded, BTC);
    TAKE(ln1, L * BTC); TAKE(qkv, L * BT3C); TAKE(atty, L * BTC);
    TAKE(attproj, L * BTC); TAKE(residual2, L * BTC); TAKE(ln2, L * BTC);
    TAKE(fch, L * BT4C); TAKE(fch_gelu, L * BT4C); TAKE(fcproj, L * BTC);
    TAKE(residual3, L * BTC);
    TAKE(lnf, BTC); TAKE(logits, BT * c.Vp);
#undef TAKE
    a.total = o;
    return a;
}

// ---------------------------------------------------------------------------
// Kernels

__device__ float block_sum(float v, float* sh) {
    int tid = threadIdx.x;
    sh[tid] = v;
    __syncthreads();
    for (int s = blockDim.x / 2; s > 0; s >>= 1) {
        if (tid < s) sh[tid] += sh[tid + s];
        __syncthreads();
    }
    float r = sh[0];
    __syncthreads();
    return r;
}

__device__ float block_max(float v, float* sh) {
    int tid = threadIdx.x;
    sh[tid] = v;
    __syncthreads();
    for (int s = blockDim.x / 2; s > 0; s >>= 1) {
        if (tid < s) sh[tid] = fmaxf(sh[tid], sh[tid + s]);
        __syncthreads();
    }
    float r = sh[0];
    __syncthreads();
    return r;
}

__global__ void encoder_forward_kernel(float* out, const uint32_t* inp,
                                       const float* wte, const float* wpe,
                                       int B, int T, int C) {
    size_t idx = blockIdx.x * (size_t)blockDim.x + threadIdx.x;
    size_t total = (size_t)B * T * C;
    if (idx >= total) return;
    size_t bt = idx / C;
    size_t i = idx % C;
    uint32_t tok = inp[bt];
    size_t t = bt % T;
    out[idx] = wte[(size_t)tok * C + i] + wpe[t * C + i];
}

__global__ void encoder_backward_kernel(float* dwte, float* dwpe,
                                        const float* dout, const uint32_t* inp,
                                        int B, int T, int C) {
    size_t idx = blockIdx.x * (size_t)blockDim.x + threadIdx.x;
    size_t total = (size_t)B * T * C;
    if (idx >= total) return;
    size_t bt = idx / C;
    size_t i = idx % C;
    uint32_t tok = inp[bt];
    size_t t = bt % T;
    float d = dout[idx];
    atomicAdd(&dwte[(size_t)tok * C + i], d);
    atomicAdd(&dwpe[t * C + i], d);
}

__global__ void layernorm_forward_kernel(float* out, float* mean_out, float* rstd_out,
                                         const float* inp, const float* w, const float* b,
                                         int rows, int C) {
    int row = blockIdx.x;
    if (row >= rows) return;
    int tid = threadIdx.x;
    __shared__ float sh[256];
    const float* x = inp + (size_t)row * C;
    float* y = out + (size_t)row * C;
    float s = 0.0f;
    for (int i = tid; i < C; i += blockDim.x) s += x[i];
    float mean = block_sum(s, sh) / (float)C;
    float v = 0.0f;
    for (int i = tid; i < C; i += blockDim.x) {
        float d = x[i] - mean;
        v += d * d;
    }
    float rstd = 1.0f / sqrtf(block_sum(v, sh) / (float)C + 1e-5f);
    mean_out[row] = mean;
    rstd_out[row] = rstd;
    for (int i = tid; i < C; i += blockDim.x) {
        y[i] = (x[i] - mean) * rstd * w[i] + b[i];
    }
}

__global__ void layernorm_backward_kernel(float* dinp, float* dweight, float* dbias,
                                          const float* dout, const float* inp,
                                          const float* weight, const float* mean_in,
                                          const float* rstd_in, int rows, int C) {
    int row = blockIdx.x;
    if (row >= rows) return;
    int tid = threadIdx.x;
    __shared__ float sh1[256];
    __shared__ float sh2[256];
    const float* x = inp + (size_t)row * C;
    const float* dy = dout + (size_t)row * C;
    float* dx = dinp + (size_t)row * C;
    float mean = mean_in[row];
    float rstd = rstd_in[row];
    float dm = 0.0f, dn = 0.0f;
    for (int i = tid; i < C; i += blockDim.x) {
        float norm = (x[i] - mean) * rstd;
        float dnorm = weight[i] * dy[i];
        dm += dnorm;
        dn += dnorm * norm;
    }
    dm = block_sum(dm, sh1) / (float)C;
    dn = block_sum(dn, sh2) / (float)C;
    for (int i = tid; i < C; i += blockDim.x) {
        float norm = (x[i] - mean) * rstd;
        float dnorm = weight[i] * dy[i];
        atomicAdd(&dbias[i], dy[i]);
        atomicAdd(&dweight[i], norm * dy[i]);
        dx[i] += rstd * (dnorm - dm - norm * dn);
    }
}

__global__ void add_bias_kernel(float* out, const float* bias, int BT, int OC) {
    size_t idx = blockIdx.x * (size_t)blockDim.x + threadIdx.x;
    size_t total = (size_t)BT * OC;
    if (idx >= total) return;
    out[idx] += bias[idx % OC];
}

__global__ void bias_backward_kernel(float* dbias, const float* dout, int BT, int OC) {
    int o = blockIdx.x * blockDim.x + threadIdx.x;
    if (o >= OC) return;
    float acc = 0.0f;
    for (int bt = 0; bt < BT; bt++) acc += dout[(size_t)bt * OC + o];
    dbias[o] += acc;
}

__global__ void gelu_forward_kernel(float* out, const float* inp, size_t n) {
    size_t i = blockIdx.x * (size_t)blockDim.x + threadIdx.x;
    if (i >= n) return;
    const float c = 0.044715f;
    const float s = 0.7978845608028654f;
    float x = inp[i];
    out[i] = 0.5f * x * (1.0f + tanhf(s * (x + c * x * x * x)));
}

__global__ void gelu_backward_kernel(float* dinp, const float* inp, const float* dout, size_t n) {
    size_t i = blockIdx.x * (size_t)blockDim.x + threadIdx.x;
    if (i >= n) return;
    const float c = 0.044715f;
    const float s = 0.7978845608028654f;
    float x = inp[i];
    float u = s * (x + c * x * x * x);
    float t = tanhf(u);
    float du = s * (1.0f + 3.0f * c * x * x);
    float d = 0.5f * (1.0f + t) + 0.5f * x * (1.0f - t * t) * du;
    dinp[i] += dout[i] * d;
}

__global__ void residual_forward_kernel(float* out, const float* a, const float* b, size_t n) {
    size_t i = blockIdx.x * (size_t)blockDim.x + threadIdx.x;
    if (i < n) out[i] = a[i] + b[i];
}

__global__ void residual_backward_kernel(float* da, float* db, const float* dout, size_t n) {
    size_t i = blockIdx.x * (size_t)blockDim.x + threadIdx.x;
    if (i >= n) return;
    float d = dout[i];
    da[i] += d;
    db[i] += d;
}

__global__ void attention_forward_kernel(float* out, float* att, const float* inp,
                                         int B, int T, int C, int NH) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int total = B * NH * T;
    if (idx >= total) return;
    int t = idx % T;
    int tmp = idx / T;
    int h = tmp % NH;
    int b = tmp / NH;
    int C3 = 3 * C;
    int hs = C / NH;
    float scale = 1.0f / sqrtf((float)hs);
    const float* q = inp + ((size_t)b * T + t) * C3 + h * hs;
    float* arow = att + (((size_t)b * NH + h) * T + t) * T;
    float mx = -1e30f;
    for (int t2 = 0; t2 <= t; t2++) {
        const float* k = inp + ((size_t)b * T + t2) * C3 + h * hs + C;
        float dot = 0.0f;
        for (int i = 0; i < hs; i++) dot += q[i] * k[i];
        dot *= scale;
        arow[t2] = dot;
        mx = fmaxf(mx, dot);
    }
    float sum = 0.0f;
    for (int t2 = 0; t2 <= t; t2++) {
        float e = expf(arow[t2] - mx);
        arow[t2] = e;
        sum += e;
    }
    float inv = sum > 0.0f ? 1.0f / sum : 0.0f;
    for (int t2 = 0; t2 < T; t2++) {
        if (t2 <= t) arow[t2] *= inv;
        else arow[t2] = 0.0f;
    }
    float* orow = out + ((size_t)b * T + t) * C + h * hs;
    for (int i = 0; i < hs; i++) {
        float acc = 0.0f;
        for (int t2 = 0; t2 <= t; t2++) {
            const float* v = inp + ((size_t)b * T + t2) * C3 + h * hs + 2 * C;
            acc += arow[t2] * v[i];
        }
        orow[i] = acc;
    }
}

__global__ void attention_backward_kernel(float* dinp, const float* dout,
                                          const float* inp, const float* att,
                                          int B, int T, int C, int NH) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int total = B * NH * T;
    if (idx >= total) return;
    int t = idx % T;
    int tmp = idx / T;
    int h = tmp % NH;
    int b = tmp / NH;
    int C3 = 3 * C;
    int hs = C / NH;
    float scale = 1.0f / sqrtf((float)hs);
    const float* arow = att + (((size_t)b * NH + h) * T + t) * T;
    const float* doutrow = dout + ((size_t)b * T + t) * C + h * hs;
    const float* q = inp + ((size_t)b * T + t) * C3 + h * hs;
    float* dq = dinp + ((size_t)b * T + t) * C3 + h * hs;
    float dot = 0.0f;
    for (int t2 = 0; t2 <= t; t2++) {
        const float* v = inp + ((size_t)b * T + t2) * C3 + h * hs + 2 * C;
        float datt = 0.0f;
        float* dv = dinp + ((size_t)b * T + t2) * C3 + h * hs + 2 * C;
        for (int i = 0; i < hs; i++) {
            float d = doutrow[i];
            datt += v[i] * d;
            atomicAdd(&dv[i], arow[t2] * d);
        }
        dot += arow[t2] * datt;
    }
    for (int t2 = 0; t2 <= t; t2++) {
        const float* v = inp + ((size_t)b * T + t2) * C3 + h * hs + 2 * C;
        float datt = 0.0f;
        for (int i = 0; i < hs; i++) datt += v[i] * doutrow[i];
        float dp = arow[t2] * (datt - dot);
        const float* k = inp + ((size_t)b * T + t2) * C3 + h * hs + C;
        float* dk = dinp + ((size_t)b * T + t2) * C3 + h * hs + C;
        for (int i = 0; i < hs; i++) {
            dq[i] += k[i] * dp * scale;
            atomicAdd(&dk[i], q[i] * dp * scale);
        }
    }
}

__global__ void softmax_forward_kernel(float* probs, const float* logits, int BT, int V, int Vp) {
    int row = blockIdx.x;
    if (row >= BT) return;
    int tid = threadIdx.x;
    __shared__ float sh[256];
    const float* lr = logits + (size_t)row * Vp;
    float* pr = probs + (size_t)row * Vp;
    float mx = -1e30f;
    for (int i = tid; i < V; i += blockDim.x) mx = fmaxf(mx, lr[i]);
    mx = block_max(mx, sh);
    float sum = 0.0f;
    for (int i = tid; i < V; i += blockDim.x) {
        float e = expf(lr[i] - mx);
        pr[i] = e;
        sum += e;
    }
    float inv = 1.0f / block_sum(sum, sh);
    for (int i = tid; i < V; i += blockDim.x) pr[i] *= inv;
    for (int i = V + tid; i < Vp; i += blockDim.x) pr[i] = 0.0f;
}

__global__ void ce_loss_kernel(float* losses, const float* probs, const uint32_t* targets,
                               int BT, int Vp) {
    int r = blockIdx.x * blockDim.x + threadIdx.x;
    if (r >= BT) return;
    uint32_t ix = targets[r];
    losses[r] = -logf(probs[(size_t)r * Vp + ix]);
}

__global__ void ce_softmax_backward_kernel(float* dlogits, const float* probs,
                                            const uint32_t* targets, int BT, int V, int Vp) {
    size_t idx = blockIdx.x * (size_t)blockDim.x + threadIdx.x;
    size_t total = (size_t)BT * Vp;
    if (idx >= total) return;
    int j = (int)(idx % Vp);
    int r = (int)(idx / Vp);
    float dloss = 1.0f / (float)BT;
    float v = 0.0f;
    if (j < V) {
        uint32_t ix = targets[r];
        float ind = ((uint32_t)j == ix) ? 1.0f : 0.0f;
        v = (probs[idx] - ind) * dloss;
    }
    dlogits[idx] = v;
}

__global__ void adamw_kernel(float* p, const float* g, float* m, float* v,
                             size_t n, float lr, float b1, float b2, float eps,
                             float wd, float b1t, float b2t) {
    size_t i = blockIdx.x * (size_t)blockDim.x + threadIdx.x;
    if (i >= n) return;
    float gi = g[i];
    float mi = b1 * m[i] + (1.0f - b1) * gi;
    float vi = b2 * v[i] + (1.0f - b2) * gi * gi;
    m[i] = mi;
    v[i] = vi;
    float mhat = mi / (1.0f - b1t);
    float vhat = vi / (1.0f - b2t);
    p[i] = p[i] - lr * (mhat / (sqrtf(vhat) + eps) + wd * p[i]);
}

// ---------------------------------------------------------------------------
// Host helpers

static inline int ceil_div(size_t a, size_t b) { return (int)((a + b - 1) / b); }

static int read_model(const std::string& path, Config& cfg,
                      std::vector<float>& host_params) {
    std::ifstream f(path, std::ios::binary);
    if (!f) { fprintf(stderr, "llm-train-cuda: cannot open input model %s\n", path.c_str()); return 1; }
    int32_t hdr[256];
    f.read((char*)hdr, sizeof(hdr));
    if (!f || hdr[0] != 20240326 || hdr[1] != 3) {
        fprintf(stderr, "llm-train-cuda: bad model header/version\n");
        return 1;
    }
    cfg.maxT = (size_t)hdr[2];
    cfg.V = (size_t)hdr[3];
    cfg.L = (size_t)hdr[4];
    cfg.NH = (size_t)hdr[5];
    cfg.C = (size_t)hdr[6];
    cfg.Vp = (size_t)hdr[7];
    size_t sizes[NUM_PARAM];
    param_sizes(cfg, sizes);
    size_t total = 0;
    for (int i = 0; i < NUM_PARAM; i++) total += sizes[i];
    host_params.resize(total);
    f.read((char*)host_params.data(), (std::streamsize)total * sizeof(float));
    if (!f) { fprintf(stderr, "llm-train-cuda: truncated model file\n"); return 1; }
    return 0;
}

static int write_model(const std::string& path, const Config& cfg,
                       const std::vector<float>& host_params) {
    std::ofstream f(path, std::ios::binary);
    if (!f) { fprintf(stderr, "llm-train-cuda: cannot create output model %s\n", path.c_str()); return 1; }
    int32_t hdr[256];
    memset(hdr, 0, sizeof(hdr));
    hdr[0] = 20240326; hdr[1] = 3;
    hdr[2] = (int32_t)cfg.maxT; hdr[3] = (int32_t)cfg.V;
    hdr[4] = (int32_t)cfg.L; hdr[5] = (int32_t)cfg.NH;
    hdr[6] = (int32_t)cfg.C; hdr[7] = (int32_t)cfg.Vp;
    f.write((const char*)hdr, sizeof(hdr));
    f.write((const char*)host_params.data(), (std::streamsize)host_params.size() * sizeof(float));
    if (!f) { fprintf(stderr, "llm-train-cuda: model write failed\n"); return 1; }
    return 0;
}

static int read_tokens(const std::string& path, size_t V, size_t need,
                       std::vector<uint32_t>& tokens) {
    tokens.clear();
    if (path.empty() || path == "-") {
        tokens.reserve(need + 16);
        for (size_t i = 0; i < need + 16; i++) {
            uint64_t x = (uint64_t)i * 6364136223846793005ULL + 1442695040888963407ULL;
            tokens.push_back((uint32_t)((x >> 33) % V));
        }
        return 0;
    }
    std::ifstream f(path, std::ios::binary);
    if (!f) { fprintf(stderr, "llm-train-cuda: cannot open tokens %s\n", path.c_str()); return 1; }
    int32_t hdr[256];
    f.read((char*)hdr, sizeof(hdr));
    if (!f || hdr[0] != 20240520 || hdr[1] != 1 || hdr[2] <= 0) {
        fprintf(stderr, "llm-train-cuda: bad tokens header\n");
        return 1;
    }
    size_t n = (size_t)hdr[2];
    std::vector<uint16_t> raw(n);
    f.read((char*)raw.data(), (std::streamsize)n * 2);
    if (!f) { fprintf(stderr, "llm-train-cuda: truncated tokens file\n"); return 1; }
    tokens.resize(n);
    for (size_t i = 0; i < n; i++) {
        if (raw[i] >= V) { fprintf(stderr, "llm-train-cuda: token out of range\n"); return 1; }
        tokens[i] = raw[i];
    }
    return 0;
}

static int matmul_fwd(cublasHandle_t h, float* out, const float* inp, const float* w,
                      const float* bias, int BT, int C, int OC) {
    const float alpha = 1.0f, beta = 0.0f;
    CK_CUBLAS(cublasSgemm(h, CUBLAS_OP_T, CUBLAS_OP_N, OC, BT, C,
                          &alpha, w, C, inp, C, &beta, out, OC));
    if (bias) add_bias_kernel<<<ceil_div((size_t)BT * OC, 256), 256>>>(out, bias, BT, OC);
    return 0;
}

static int matmul_bwd(cublasHandle_t h, float* dinp, float* dw, float* db,
                      const float* dout, const float* inp, const float* w,
                      bool has_bias, int BT, int C, int OC) {
    const float alpha = 1.0f, beta = 1.0f;
    // dinp += dout * w
    CK_CUBLAS(cublasSgemm(h, CUBLAS_OP_N, CUBLAS_OP_N, C, BT, OC,
                          &alpha, w, C, dout, OC, &beta, dinp, C));
    // dw += dout^T * inp
    CK_CUBLAS(cublasSgemm(h, CUBLAS_OP_N, CUBLAS_OP_T, C, OC, BT,
                          &alpha, inp, C, dout, OC, &beta, dw, C));
    if (has_bias) bias_backward_kernel<<<ceil_div((size_t)OC, 256), 256>>>(db, dout, BT, OC);
    return 0;
}

// ---------------------------------------------------------------------------
// Main C ABI

extern "C" int llm_cuda_train(const char* model_in, size_t in_len,
                              const char* model_out, size_t out_len,
                              const char* tokens_path, size_t tok_len,
                              size_t steps, size_t B_sz, size_t T_sz, float lr) {
    (void)in_len; (void)out_len; (void)tok_len;
    Config cfg;
    std::string in_path(model_in, in_len);
    std::string out_path(model_out, out_len);
    std::string tokens_str(tokens_path, tok_len);
    std::vector<float> host_params;
    if (read_model(in_path, cfg, host_params) != 0) return 2;
    const int B = (int)B_sz;
    const int T = (int)T_sz;
    if (B <= 0 || T <= 0 || (size_t)T > cfg.maxT) {
        fprintf(stderr, "llm-train-cuda: invalid B/T\n");
        return 2;
    }
    const int BT = B * T;
    const int C = (int)cfg.C;
    const int L = (int)cfg.L;
    const int NH = (int)cfg.NH;
    const int V = (int)cfg.V;
    const int Vp = (int)cfg.Vp;

    std::vector<uint32_t> tokens;
    if (read_tokens(tokens_str, cfg.V,
                    steps * (size_t)BT + (size_t)BT + 2, tokens) != 0) return 2;

    printf("[GPT-2 train cuda]\n");
    printf("max_seq_len: %zu\n", cfg.maxT);
    printf("vocab_size: %zu\n", cfg.V);
    printf("padded_vocab_size: %zu\n", cfg.Vp);
    printf("num_layers: %zu\n", cfg.L);
    printf("num_heads: %zu\n", cfg.NH);
    printf("channels: %zu\n", cfg.C);
    printf("tokens: %zu B: %d T: %d steps: %zu lr: %f\n", tokens.size(), B, T, steps, lr);
    fflush(stdout);

    size_t sizes[NUM_PARAM];
    param_sizes(cfg, sizes);
    size_t total_params = 0;
    for (int i = 0; i < NUM_PARAM; i++) total_params += sizes[i];

    cublasHandle_t cublas;
    if (cublasCreate(&cublas) != CUBLAS_STATUS_SUCCESS) {
        fprintf(stderr, "llm-train-cuda: cublasCreate failed\n");
        return 3;
    }
    cublasSetStream(cublas, 0);

    float *p_base = nullptr, *g_base = nullptr, *m_base = nullptr, *v_base = nullptr;
    float *acts_base = nullptr, *dacts_base = nullptr;
    uint32_t *inputs_dev = nullptr, *targets_dev = nullptr;
    CK_CUDA(cudaMalloc(&p_base, total_params * sizeof(float)));
    CK_CUDA(cudaMalloc(&g_base, total_params * sizeof(float)));
    CK_CUDA(cudaMalloc(&m_base, total_params * sizeof(float)));
    CK_CUDA(cudaMalloc(&v_base, total_params * sizeof(float)));
    CK_CUDA(cudaMemcpy(p_base, host_params.data(), total_params * sizeof(float), cudaMemcpyHostToDevice));
    CK_CUDA(cudaMemset(g_base, 0, total_params * sizeof(float)));
    CK_CUDA(cudaMemset(m_base, 0, total_params * sizeof(float)));
    CK_CUDA(cudaMemset(v_base, 0, total_params * sizeof(float)));
    Params P = map_params(p_base, sizes, nullptr);
    Params G = map_params(g_base, sizes, nullptr);
    Params M = map_params(m_base, sizes, nullptr);
    Params Vv = map_params(v_base, sizes, nullptr);

    Acts tmp_acts = make_acts(nullptr, cfg, B, T, true);
    size_t acts_total = tmp_acts.total;
    GradActs tmp_ga = make_gradacts(nullptr, cfg, B, T);
    size_t ga_total = tmp_ga.total;
    CK_CUDA(cudaMalloc(&acts_base, acts_total * sizeof(float)));
    CK_CUDA(cudaMalloc(&dacts_base, ga_total * sizeof(float)));
    Acts A = make_acts(acts_base, cfg, B, T, true);
    GradActs DA = make_gradacts(dacts_base, cfg, B, T);
    CK_CUDA(cudaMemset(acts_base, 0, acts_total * sizeof(float)));
    CK_CUDA(cudaMemset(dacts_base, 0, ga_total * sizeof(float)));

    CK_CUDA(cudaMalloc(&inputs_dev, (size_t)BT * sizeof(uint32_t)));
    CK_CUDA(cudaMalloc(&targets_dev, (size_t)BT * sizeof(uint32_t)));
    std::vector<uint32_t> host_in(BT), host_tgt(BT);
    std::vector<float> host_loss(BT);

    const size_t BTC = (size_t)BT * C;
    const size_t BT3C = BTC * 3;
    const size_t BT4C = BTC * 4;
    const size_t ATT = (size_t)B * NH * T * T;
    const size_t CC = (size_t)C * C;
    const size_t C3 = (size_t)3 * C;
    const size_t C4 = (size_t)4 * C;

    for (size_t step = 0; step < steps; step++) {
        size_t tok_off = (step * (size_t)BT) % tokens.size();
        for (int i = 0; i < BT; i++) {
            host_in[i] = tokens[(tok_off + i) % tokens.size()];
            host_tgt[i] = tokens[(tok_off + i + 1) % tokens.size()];
        }
        CK_CUDA(cudaMemcpy(inputs_dev, host_in.data(), (size_t)BT * sizeof(uint32_t), cudaMemcpyHostToDevice));
        CK_CUDA(cudaMemcpy(targets_dev, host_tgt.data(), (size_t)BT * sizeof(uint32_t), cudaMemcpyHostToDevice));
        CK_CUDA(cudaMemset(g_base, 0, total_params * sizeof(float)));
        CK_CUDA(cudaMemset(dacts_base, 0, ga_total * sizeof(float)));

        // ---- forward ----
        encoder_forward_kernel<<<ceil_div(BTC, 256), 256>>>(A.encoded, inputs_dev, P.wte, P.wpe, B, T, C);
        for (int l = 0; l < L; l++) {
            const float* residual = (l == 0) ? A.encoded : (A.residual3 + (size_t)(l - 1) * BTC);
            layernorm_forward_kernel<<<BT, 256>>>(A.ln1 + l * BTC, A.ln1_mean + l * BT, A.ln1_rstd + l * BT,
                                                  residual, P.ln1w + l * C, P.ln1b + l * C,
                                                  BT, C);
            if (matmul_fwd(cublas, A.qkv + l * BT3C, A.ln1 + l * BTC,
                           P.qkvw + l * (size_t)(3 * C) * C, P.qkvb + l * C3, BT, C, 3 * C) != 0) return 4;
            attention_forward_kernel<<<ceil_div((size_t)B * NH * T, 256), 256>>>(
                A.atty + l * BTC, A.att + l * ATT, A.qkv + l * BT3C, B, T, C, NH);
            if (matmul_fwd(cublas, A.attproj + l * BTC, A.atty + l * BTC,
                           P.attprojw + l * CC, P.attprojb + l * C, BT, C, C) != 0) return 4;
            residual_forward_kernel<<<ceil_div(BTC, 256), 256>>>(
                A.residual2 + l * BTC, residual, A.attproj + l * BTC, BTC);
            layernorm_forward_kernel<<<BT, 256>>>(A.ln2 + l * BTC, A.ln2_mean + l * BT, A.ln2_rstd + l * BT,
                                                  A.residual2 + l * BTC, P.ln2w + l * C, P.ln2b + l * C,
                                                  BT, C);
            if (matmul_fwd(cublas, A.fch + l * BT4C, A.ln2 + l * BTC,
                           P.fcw + l * (size_t)(4 * C) * C, P.fcb + l * C4, BT, C, 4 * C) != 0) return 4;
            gelu_forward_kernel<<<ceil_div(BT4C, 256), 256>>>(
                A.fch_gelu + l * BT4C, A.fch + l * BT4C, BT4C);
            if (matmul_fwd(cublas, A.fcproj + l * BTC, A.fch_gelu + l * BT4C,
                           P.fcprojw + l * (size_t)C * (4 * C), P.fcprojb + l * C, BT, 4 * C, C) != 0) return 4;
            residual_forward_kernel<<<ceil_div(BTC, 256), 256>>>(
                A.residual3 + l * BTC, A.residual2 + l * BTC, A.fcproj + l * BTC, BTC);
        }
        const float* last_res = A.residual3 + (size_t)(L - 1) * BTC;
        layernorm_forward_kernel<<<BT, 256>>>(A.lnf, A.lnf_mean, A.lnf_rstd,
                                              last_res, P.lnfw, P.lnfb, BT, C);
        if (matmul_fwd(cublas, A.logits, A.lnf, P.wte, nullptr, BT, C, Vp) != 0) return 4;
        softmax_forward_kernel<<<BT, 256>>>(A.probs, A.logits, BT, V, Vp);
        ce_loss_kernel<<<ceil_div(BT, 256), 256>>>(A.losses, A.probs, targets_dev, BT, Vp);
        CK_CUDA(cudaMemcpy(host_loss.data(), A.losses, (size_t)BT * sizeof(float), cudaMemcpyDeviceToHost));
        float loss = 0.0f;
        for (int i = 0; i < BT; i++) loss += host_loss[i];
        loss /= (float)BT;

        // ---- backward ----
        ce_softmax_backward_kernel<<<ceil_div((size_t)BT * Vp, 256), 256>>>(
            DA.logits, A.probs, targets_dev, BT, V, Vp);
        if (matmul_bwd(cublas, DA.lnf, G.wte, G.lnfb, DA.logits, A.lnf, P.wte,
                       false, BT, C, Vp) != 0) return 4;
        layernorm_backward_kernel<<<BT, 256>>>(
            DA.residual3 + (size_t)(L - 1) * BTC, G.lnfw, G.lnfb, DA.lnf,
            A.residual3 + (size_t)(L - 1) * BTC, P.lnfw, A.lnf_mean, A.lnf_rstd, BT, C);

        for (int l = L - 1; l >= 0; l--) {
            const float* residual = (l == 0) ? A.encoded : (A.residual3 + (size_t)(l - 1) * BTC);
            float* dres = (l == 0) ? DA.encoded : (DA.residual3 + (size_t)(l - 1) * BTC);
            residual_backward_kernel<<<ceil_div(BTC, 256), 256>>>(
                DA.residual2 + l * BTC, DA.fcproj + l * BTC, DA.residual3 + l * BTC, BTC);
            if (matmul_bwd(cublas, DA.fch_gelu + l * BT4C,
                           G.fcprojw + l * (size_t)C * (4 * C), G.fcprojb + l * C,
                           DA.fcproj + l * BTC, A.fch_gelu + l * BT4C,
                           P.fcprojw + l * (size_t)C * (4 * C), true, BT, 4 * C, C) != 0) return 4;
            gelu_backward_kernel<<<ceil_div(BT4C, 256), 256>>>(
                DA.fch + l * BT4C, A.fch + l * BT4C, DA.fch_gelu + l * BT4C, BT4C);
            if (matmul_bwd(cublas, DA.ln2 + l * BTC,
                           G.fcw + l * (size_t)(4 * C) * C, G.fcb + l * C4,
                           DA.fch + l * BT4C, A.ln2 + l * BTC,
                           P.fcw + l * (size_t)(4 * C) * C, true, BT, C, 4 * C) != 0) return 4;
            layernorm_backward_kernel<<<BT, 256>>>(
                DA.residual2 + l * BTC, G.ln2w + l * C, G.ln2b + l * C,
                DA.ln2 + l * BTC, A.residual2 + l * BTC, P.ln2w + l * C,
                A.ln2_mean + l * BT, A.ln2_rstd + l * BT, BT, C);
            residual_backward_kernel<<<ceil_div(BTC, 256), 256>>>(
                dres, DA.attproj + l * BTC, DA.residual2 + l * BTC, BTC);
            if (matmul_bwd(cublas, DA.atty + l * BTC,
                           G.attprojw + l * CC, G.attprojb + l * C,
                           DA.attproj + l * BTC, A.atty + l * BTC,
                           P.attprojw + l * CC, true, BT, C, C) != 0) return 4;
            attention_backward_kernel<<<ceil_div((size_t)B * NH * T, 256), 256>>>(
                DA.qkv + l * BT3C, DA.atty + l * BTC, A.qkv + l * BT3C, A.att + l * ATT,
                B, T, C, NH);
            if (matmul_bwd(cublas, DA.ln1 + l * BTC,
                           G.qkvw + l * (size_t)(3 * C) * C, G.qkvb + l * C3,
                           DA.qkv + l * BT3C, A.ln1 + l * BTC,
                           P.qkvw + l * (size_t)(3 * C) * C, true, BT, C, 3 * C) != 0) return 4;
            layernorm_backward_kernel<<<BT, 256>>>(
                dres, G.ln1w + l * C, G.ln1b + l * C, DA.ln1 + l * BTC,
                residual, P.ln1w + l * C, A.ln1_mean + l * BT, A.ln1_rstd + l * BT, BT, C);
        }
        encoder_backward_kernel<<<ceil_div(BTC, 256), 256>>>(
            G.wte, G.wpe, DA.encoded, inputs_dev, B, T, C);

        // ---- AdamW ----
        float b1 = 0.9f, b2 = 0.999f, eps = 1e-8f, wd = 0.0f;
        float b1t = powf(b1, (float)(step + 1));
        float b2t = powf(b2, (float)(step + 1));
        float* ps[16] = {P.wte, P.wpe, P.ln1w, P.ln1b, P.qkvw, P.qkvb, P.attprojw, P.attprojb,
                         P.ln2w, P.ln2b, P.fcw, P.fcb, P.fcprojw, P.fcprojb, P.lnfw, P.lnfb};
        float* gs[16] = {G.wte, G.wpe, G.ln1w, G.ln1b, G.qkvw, G.qkvb, G.attprojw, G.attprojb,
                         G.ln2w, G.ln2b, G.fcw, G.fcb, G.fcprojw, G.fcprojb, G.lnfw, G.lnfb};
        float* ms[16] = {M.wte, M.wpe, M.ln1w, M.ln1b, M.qkvw, M.qkvb, M.attprojw, M.attprojb,
                         M.ln2w, M.ln2b, M.fcw, M.fcb, M.fcprojw, M.fcprojb, M.lnfw, M.lnfb};
        float* vs[16] = {Vv.wte, Vv.wpe, Vv.ln1w, Vv.ln1b, Vv.qkvw, Vv.qkvb, Vv.attprojw, Vv.attprojb,
                         Vv.ln2w, Vv.ln2b, Vv.fcw, Vv.fcb, Vv.fcprojw, Vv.fcprojb, Vv.lnfw, Vv.lnfb};
        for (int i = 0; i < 16; i++) {
            adamw_kernel<<<ceil_div(sizes[i], 256), 256>>>(
                ps[i], gs[i], ms[i], vs[i], sizes[i], lr, b1, b2, eps, wd, b1t, b2t);
        }
        printf("step %zu train loss %f\n", step, loss);
        fflush(stdout);
    }

    // download and save
    CK_CUDA(cudaMemcpy(host_params.data(), p_base, total_params * sizeof(float), cudaMemcpyDeviceToHost));
    if (write_model(out_path, cfg, host_params) != 0) return 5;
    printf("saved %s\n", out_path.c_str());
    fflush(stdout);

    cudaFree(p_base); cudaFree(g_base); cudaFree(m_base); cudaFree(v_base);
    cudaFree(acts_base); cudaFree(dacts_base);
    cudaFree(inputs_dev); cudaFree(targets_dev);
    cublasDestroy(cublas);
    return 0;
}

// ---------------------------------------------------------------------------
// CUDA prompt generation (greedy), reusing the same checkpoint and forward math

extern "C" int llm_cuda_generate(const char* model_path, size_t model_len,
                                 const uint32_t* prompt_ids, size_t prompt_len,
                                 uint32_t* out_ids, size_t max_new,
                                 uint32_t eot_token) {
    std::string mp(model_path, model_len);
    Config cfg;
    std::vector<float> host_params;
    if (read_model(mp, cfg, host_params) != 0) return -1;
    if (max_new == 0 || prompt_len == 0) return 0;
    if (prompt_len + max_new > cfg.maxT) {
        fprintf(stderr, "llm-train-cuda: prompt + max_new exceeds max_seq_len\n");
        return -1;
    }
    const int B = 1;
    const int T = (int)(prompt_len + max_new);
    const int C = (int)cfg.C;
    const int L = (int)cfg.L;
    const int NH = (int)cfg.NH;
    const int V = (int)cfg.V;
    const int Vp = (int)cfg.Vp;

    size_t sizes[NUM_PARAM];
    param_sizes(cfg, sizes);
    size_t total_params = 0;
    for (int i = 0; i < NUM_PARAM; i++) total_params += sizes[i];

    cublasHandle_t cublas;
    if (cublasCreate(&cublas) != CUBLAS_STATUS_SUCCESS) {
        fprintf(stderr, "llm-train-cuda: cublasCreate failed\n");
        return -2;
    }
    cublasSetStream(cublas, 0);

    float* p_base = nullptr;
    float* acts_base = nullptr;
    uint32_t* inputs_dev = nullptr;
    CK_CUDA(cudaMalloc(&p_base, total_params * sizeof(float)));
    CK_CUDA(cudaMemcpy(p_base, host_params.data(), total_params * sizeof(float), cudaMemcpyHostToDevice));
    Params P = map_params(p_base, sizes, nullptr);

    Acts tmp = make_acts(nullptr, cfg, B, T, true);
    CK_CUDA(cudaMalloc(&acts_base, tmp.total * sizeof(float)));
    Acts A = make_acts(acts_base, cfg, B, T, true);
    CK_CUDA(cudaMalloc(&inputs_dev, (size_t)T * sizeof(uint32_t)));

    std::vector<uint32_t> toks((size_t)T, eot_token);
    for (size_t i = 0; i < prompt_len; i++) toks[i] = prompt_ids[i];
    std::vector<float> probs_row(cfg.V);

    const size_t BTC = (size_t)B * T * C;
    const size_t BT3C = BTC * 3;
    const size_t BT4C = BTC * 4;
    const size_t ATT = (size_t)B * NH * T * T;
    const size_t CC = (size_t)C * C;
    const size_t C3 = (size_t)3 * C;
    const size_t C4 = (size_t)4 * C;

    size_t out_count = 0;
    for (size_t step = 0; step < max_new; step++) {
        CK_CUDA(cudaMemcpy(inputs_dev, toks.data(), (size_t)T * sizeof(uint32_t), cudaMemcpyHostToDevice));

        encoder_forward_kernel<<<ceil_div(BTC, 256), 256>>>(A.encoded, inputs_dev, P.wte, P.wpe, B, T, C);
        for (int l = 0; l < L; l++) {
            const float* residual = (l == 0) ? A.encoded : (A.residual3 + (size_t)(l - 1) * BTC);
            layernorm_forward_kernel<<<T, 256>>>(A.ln1 + l * BTC, A.ln1_mean + l * T, A.ln1_rstd + l * T,
                                                 residual, P.ln1w + l * C, P.ln1b + l * C, T, C);
            if (matmul_fwd(cublas, A.qkv + l * BT3C, A.ln1 + l * BTC,
                           P.qkvw + l * (size_t)(3 * C) * C, P.qkvb + l * C3, T, C, 3 * C) != 0) return -3;
            attention_forward_kernel<<<ceil_div((size_t)B * NH * T, 256), 256>>>(
                A.atty + l * BTC, A.att + l * ATT, A.qkv + l * BT3C, B, T, C, NH);
            if (matmul_fwd(cublas, A.attproj + l * BTC, A.atty + l * BTC,
                           P.attprojw + l * CC, P.attprojb + l * C, T, C, C) != 0) return -3;
            residual_forward_kernel<<<ceil_div(BTC, 256), 256>>>(
                A.residual2 + l * BTC, residual, A.attproj + l * BTC, BTC);
            layernorm_forward_kernel<<<T, 256>>>(A.ln2 + l * BTC, A.ln2_mean + l * T, A.ln2_rstd + l * T,
                                                 A.residual2 + l * BTC, P.ln2w + l * C, P.ln2b + l * C, T, C);
            if (matmul_fwd(cublas, A.fch + l * BT4C, A.ln2 + l * BTC,
                           P.fcw + l * (size_t)(4 * C) * C, P.fcb + l * C4, T, C, 4 * C) != 0) return -3;
            gelu_forward_kernel<<<ceil_div(BT4C, 256), 256>>>(
                A.fch_gelu + l * BT4C, A.fch + l * BT4C, BT4C);
            if (matmul_fwd(cublas, A.fcproj + l * BTC, A.fch_gelu + l * BT4C,
                           P.fcprojw + l * (size_t)C * (4 * C), P.fcprojb + l * C, T, 4 * C, C) != 0) return -3;
            residual_forward_kernel<<<ceil_div(BTC, 256), 256>>>(
                A.residual3 + l * BTC, A.residual2 + l * BTC, A.fcproj + l * BTC, BTC);
        }
        const float* last_res = A.residual3 + (size_t)(L - 1) * BTC;
        layernorm_forward_kernel<<<T, 256>>>(A.lnf, A.lnf_mean, A.lnf_rstd,
                                             last_res, P.lnfw, P.lnfb, T, C);
        if (matmul_fwd(cublas, A.logits, A.lnf, P.wte, nullptr, T, C, Vp) != 0) return -3;
        softmax_forward_kernel<<<T, 256>>>(A.probs, A.logits, T, V, Vp);

        const size_t pos = prompt_len + step - 1;
        CK_CUDA(cudaMemcpy(probs_row.data(), A.probs + pos * (size_t)Vp,
                           (size_t)V * sizeof(float), cudaMemcpyDeviceToHost));
        uint32_t best = 0;
        float bestv = probs_row[0];
        for (int i = 1; i < V; i++) {
            if (probs_row[i] > bestv) {
                bestv = probs_row[i];
                best = (uint32_t)i;
            }
        }
        toks[prompt_len + step] = best;
        out_ids[out_count++] = best;
        if (best == eot_token) break;
    }

    cudaFree(p_base);
    cudaFree(acts_base);
    cudaFree(inputs_dev);
    cublasDestroy(cublas);
    return (int)out_count;
}
