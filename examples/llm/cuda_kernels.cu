// CUDA backend for examples/llm/llm_cuda.craft: GPT-2 single-token decode
// with a KV cache and cuBLAS matmuls.  Exposed through a small C ABI; the
// Craft side talks to it through cuda_model.craft.

#include <cuda_runtime.h>
#include <cublas_v2.h>

#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

__device__ float block_sum(float v, float *sh) {
    int tid = threadIdx.x;
    sh[tid] = v;
    __syncthreads();
    for (int s = (int)blockDim.x / 2; s > 0; s >>= 1) {
        if (tid < s) sh[tid] += sh[tid + s];
        __syncthreads();
    }
    float r = sh[0];
    __syncthreads();
    return r;
}

__device__ float block_max(float v, float *sh) {
    int tid = threadIdx.x;
    sh[tid] = v;
    __syncthreads();
    for (int s = (int)blockDim.x / 2; s > 0; s >>= 1) {
        if (tid < s) sh[tid] = fmaxf(sh[tid], sh[tid + s]);
        __syncthreads();
    }
    float r = sh[0];
    __syncthreads();
    return r;
}

__global__ void encoder_token_kernel(float *out, uint32_t token, size_t pos,
                                     const float *wte, const float *wpe, int C) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= C) return;
    size_t wte_ix = (size_t)token * (size_t)C;
    size_t wpe_ix = pos * (size_t)C;
    out[i] = wte[wte_ix + (size_t)i] + wpe[wpe_ix + (size_t)i];
}

__global__ void layernorm_kernel(float *out, const float *inp,
                                 const float *weight, const float *bias, int C) {
    __shared__ float sh[256];
    int tid = threadIdx.x;
    float acc = 0.0f;
    for (int i = tid; i < C; i += (int)blockDim.x) acc += inp[i];
    float mean = block_sum(acc, sh) / (float)C;
    float var = 0.0f;
    for (int i = tid; i < C; i += (int)blockDim.x) {
        float d = inp[i] - mean;
        var += d * d;
    }
    var = block_sum(var, sh) / (float)C;
    float rstd = 1.0f / sqrtf(var + 1e-5f);
    for (int i = tid; i < C; i += (int)blockDim.x) {
        float n = (inp[i] - mean) * rstd;
        out[i] = n * weight[i] + bias[i];
    }
}

__global__ void add_bias_kernel(float *out, const float *bias, int BT, int OC) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= BT * OC) return;
    out[idx] += bias[idx % OC];
}

__global__ void add_inplace_kernel(float *x, const float *y, int N) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < N) x[i] += y[i];
}

__global__ void gelu_kernel(float *out, const float *inp, int N) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= N) return;
    float x = inp[i];
    float cube = 0.044715f * x * x * x;
    float scale = 0.7978845608028654f;
    out[i] = 0.5f * x * (1.0f + tanhf(scale * (x + cube)));
}

__global__ void store_kv_kernel(float *cache, const float *qkv,
                                int layer, int T_max, int pos, int C) {
    size_t kv_base = ((size_t)layer * (size_t)T_max + (size_t)pos) * (size_t)(2 * C);
    for (int i = blockIdx.x * blockDim.x + threadIdx.x; i < C;
         i += (int)(blockDim.x * gridDim.x)) {
        cache[kv_base + (size_t)i] = qkv[(size_t)C + (size_t)i];
        cache[kv_base + (size_t)C + (size_t)i] = qkv[(size_t)(2 * C) + (size_t)i];
    }
}

__global__ void attention_single_kernel(float *out, float *scores,
                                        const float *qkv, const float *cache,
                                        int layer, int T_max, int pos,
                                        int C, int NH, int hs, float scale) {
    extern __shared__ float sh[];
    int h = blockIdx.x;
    int tid = threadIdx.x;
    int bdim = (int)blockDim.x;
    size_t layer_base = (size_t)layer * (size_t)T_max * (size_t)(2 * C);
    float *scores_h = scores + (size_t)h * (size_t)T_max;

    for (int t2 = 0; t2 <= pos; t2++) {
        size_t kbase = layer_base + (size_t)t2 * (size_t)(2 * C) + (size_t)h * (size_t)hs;
        float val = 0.0f;
        if (tid < hs) val = qkv[(size_t)h * (size_t)hs + (size_t)tid] * cache[kbase + (size_t)tid];
        float s = block_sum(val, sh);
        if (tid == 0) scores_h[t2] = s * scale;
    }
    __syncthreads();

    float lmax = -FLT_MAX;
    for (int t2 = tid; t2 <= pos; t2 += bdim) {
        if (scores_h[t2] > lmax) lmax = scores_h[t2];
    }
    float maxval = block_max(lmax, sh);
    float lsum = 0.0f;
    for (int t2 = tid; t2 <= pos; t2 += bdim) {
        float e = expf(scores_h[t2] - maxval);
        scores_h[t2] = e;
        lsum += e;
    }
    float expsum = block_sum(lsum, sh);
    float inv = expsum != 0.0f ? 1.0f / expsum : 0.0f;
    for (int t2 = tid; t2 <= pos; t2 += bdim) scores_h[t2] *= inv;
    __syncthreads();

    if (tid < hs) {
        float acc = 0.0f;
        for (int t2 = 0; t2 <= pos; t2++) {
            size_t vbase = layer_base + (size_t)t2 * (size_t)(2 * C) +
                           (size_t)C + (size_t)h * (size_t)hs;
            acc += scores_h[t2] * cache[vbase + (size_t)tid];
        }
        out[(size_t)h * (size_t)hs + (size_t)tid] = acc;
    }
}

__global__ void softmax_kernel(float *probs, const float *logits, int V, int Vp) {
    __shared__ float sh[256];
    int tid = threadIdx.x;
    float lmax = -FLT_MAX;
    for (int i = tid; i < V; i += (int)blockDim.x) {
        if (logits[i] > lmax) lmax = logits[i];
    }
    float maxval = block_max(lmax, sh);
    float lsum = 0.0f;
    for (int i = tid; i < V; i += (int)blockDim.x) {
        float e = expf(logits[i] - maxval);
        probs[i] = e;
        lsum += e;
    }
    float sum = block_sum(lsum, sh);
    for (int i = tid; i < V; i += (int)blockDim.x) probs[i] /= sum;
    for (int i = V + tid; i < Vp; i += (int)blockDim.x) probs[i] = 0.0f;
}

typedef struct {
    cublasHandle_t cublas;
    int maxT, V, Vp, L, NH, C, hs, bdim_hs, T_max;
    float *params;
    float *wte, *wpe, *ln1w, *ln1b, *qkvw, *qkvb, *attprojw, *attprojb;
    float *ln2w, *ln2b, *fcw, *fcb, *fcprojw, *fcprojb, *lnfw, *lnfb;
    float *ws;
    float *kv_cache, *hidden, *ln_buf, *qkv_buf, *atty_buf, *attproj_buf;
    float *fch_buf, *gelu_buf, *fcproj_buf, *scores, *logits, *probs;
} cuda_ctx;

static int next_pow2(int n) {
    int p = 1;
    while (p < n) p <<= 1;
    return p;
}

static int gemm(cuda_ctx *m, float *out, const float *inp, const float *weight,
                const float *bias, int BT, int C, int OC) {
    float alpha = 1.0f, beta = 0.0f;
    cublasStatus_t st = cublasSgemm(m->cublas, CUBLAS_OP_T, CUBLAS_OP_N,
                                    OC, BT, C, &alpha, weight, C, inp, C,
                                    &beta, out, OC);
    if (st != CUBLAS_STATUS_SUCCESS) return 2000 + (int)st;
    if (bias != nullptr) {
        int total = BT * OC;
        int blocks = (total + 255) / 256;
        add_bias_kernel<<<blocks, 256>>>(out, bias, BT, OC);
    }
    return 0;
}

static void free_ctx(cuda_ctx *m) {
    if (!m) return;
    if (m->cublas) cublasDestroy(m->cublas);
    if (m->params) cudaFree(m->params);
    if (m->ws) cudaFree(m->ws);
    free(m);
}

extern "C" int llm_cuda_create(const uint8_t *path, size_t path_len,
                               size_t maxT, size_t V, size_t Vp, size_t L,
                               size_t NH, size_t C, size_t T_max,
                               size_t *out_handle) {
    if (!path || !out_handle) return 1;
    if (maxT == 0 || maxT > 4096 || T_max == 0 || T_max > maxT) return 2;
    if (V == 0 || Vp < V || Vp > 1000000 || L == 0 || L > 256) return 3;
    if (NH == 0 || NH > 256 || C == 0 || C > 16384 || C % NH != 0) return 4;
    size_t hs = C / NH;
    if (hs > 1024) return 5;

    char *fname = (char *)malloc(path_len + 1);
    if (!fname) return 6;
    memcpy(fname, path, path_len);
    fname[path_len] = '\0';
    FILE *f = fopen(fname, "rb");
    free(fname);
    if (!f) return 7;

    int32_t hdr[256];
    if (fread(hdr, sizeof(int32_t), 256, f) != 256) { fclose(f); return 8; }
    if (hdr[0] != 20240326 || hdr[1] != 3) { fclose(f); return 9; }

    size_t total = 0;
    total += Vp * C;
    total += maxT * C;
    total += L * C; total += L * C;
    total += L * (3 * C) * C;
    total += L * (3 * C);
    total += L * C * C;
    total += L * C;
    total += L * C; total += L * C;
    total += L * (4 * C) * C;
    total += L * (4 * C);
    total += L * C * (4 * C);
    total += L * C;
    total += C; total += C;

    float *hbuf = (float *)malloc(total * sizeof(float));
    if (!hbuf) { fclose(f); return 10; }
    if (fread(hbuf, sizeof(float), total, f) != total) {
        free(hbuf); fclose(f); return 11;
    }
    fclose(f);

    cuda_ctx *m = (cuda_ctx *)calloc(1, sizeof(cuda_ctx));
    if (!m) { free(hbuf); return 12; }
    m->maxT = (int)maxT; m->V = (int)V; m->Vp = (int)Vp;
    m->L = (int)L; m->NH = (int)NH; m->C = (int)C;
    m->hs = (int)hs; m->bdim_hs = next_pow2((int)hs); m->T_max = (int)T_max;

    if (cudaMalloc((void **)&m->params, total * sizeof(float)) != cudaSuccess) {
        free(hbuf); free_ctx(m); return 13;
    }
    if (cudaMemcpy(m->params, hbuf, total * sizeof(float),
                   cudaMemcpyHostToDevice) != cudaSuccess) {
        free(hbuf); free_ctx(m); return 14;
    }
    free(hbuf);

    size_t off = 0;
    m->wte = m->params + off; off += Vp * C;
    m->wpe = m->params + off; off += maxT * C;
    m->ln1w = m->params + off; off += L * C;
    m->ln1b = m->params + off; off += L * C;
    m->qkvw = m->params + off; off += L * (3 * C) * C;
    m->qkvb = m->params + off; off += L * (3 * C);
    m->attprojw = m->params + off; off += L * C * C;
    m->attprojb = m->params + off; off += L * C;
    m->ln2w = m->params + off; off += L * C;
    m->ln2b = m->params + off; off += L * C;
    m->fcw = m->params + off; off += L * (4 * C) * C;
    m->fcb = m->params + off; off += L * (4 * C);
    m->fcprojw = m->params + off; off += L * C * (4 * C);
    m->fcprojb = m->params + off; off += L * C;
    m->lnfw = m->params + off; off += C;
    m->lnfb = m->params + off; off += C;

    size_t ws_floats = 0;
    size_t o_kv = ws_floats; ws_floats += L * T_max * (2 * C);
    size_t o_hidden = ws_floats; ws_floats += C;
    size_t o_ln = ws_floats; ws_floats += C;
    size_t o_qkv = ws_floats; ws_floats += 3 * C;
    size_t o_atty = ws_floats; ws_floats += C;
    size_t o_attproj = ws_floats; ws_floats += C;
    size_t o_fch = ws_floats; ws_floats += 4 * C;
    size_t o_gelu = ws_floats; ws_floats += 4 * C;
    size_t o_fcproj = ws_floats; ws_floats += C;
    size_t o_scores = ws_floats; ws_floats += NH * T_max;
    size_t o_logits = ws_floats; ws_floats += Vp;
    size_t o_probs = ws_floats; ws_floats += Vp;

    if (cudaMalloc((void **)&m->ws, ws_floats * sizeof(float)) != cudaSuccess) {
        free_ctx(m); return 15;
    }
    m->kv_cache = m->ws + o_kv;
    m->hidden = m->ws + o_hidden;
    m->ln_buf = m->ws + o_ln;
    m->qkv_buf = m->ws + o_qkv;
    m->atty_buf = m->ws + o_atty;
    m->attproj_buf = m->ws + o_attproj;
    m->fch_buf = m->ws + o_fch;
    m->gelu_buf = m->ws + o_gelu;
    m->fcproj_buf = m->ws + o_fcproj;
    m->scores = m->ws + o_scores;
    m->logits = m->ws + o_logits;
    m->probs = m->ws + o_probs;

    if (cublasCreate(&m->cublas) != CUBLAS_STATUS_SUCCESS) {
        free_ctx(m); return 16;
    }

    *out_handle = (size_t)m;
    return 0;
}

extern "C" int llm_cuda_step(size_t handle, uint32_t token, size_t pos,
                             float *out_probs, size_t out_len) {
    cuda_ctx *m = (cuda_ctx *)handle;
    if (!m || !out_probs) return 1;
    if (pos >= (size_t)m->T_max) return 2;
    if (token >= (uint32_t)m->V) return 3;
    if (out_len < (size_t)m->Vp) return 4;

    int C = m->C, L = m->L, NH = m->NH, V = m->V, Vp = m->Vp;
    int T_max = m->T_max, hs = m->hs, bdim = m->bdim_hs;
    float scale = 1.0f / sqrtf((float)hs);
    int rc;

    int blocks_c = (C + 255) / 256;
    encoder_token_kernel<<<blocks_c, 256>>>(m->hidden, token, pos, m->wte, m->wpe, C);
    for (int l = 0; l < L; l++) {
        const float *ln1w = m->ln1w + (size_t)l * C;
        const float *ln1b = m->ln1b + (size_t)l * C;
        const float *qkvw = m->qkvw + (size_t)l * (size_t)(3 * C) * C;
        const float *qkvb = m->qkvb + (size_t)l * (size_t)(3 * C);
        const float *attprojw = m->attprojw + (size_t)l * C * C;
        const float *attprojb = m->attprojb + (size_t)l * C;
        const float *ln2w = m->ln2w + (size_t)l * C;
        const float *ln2b = m->ln2b + (size_t)l * C;
        const float *fcw = m->fcw + (size_t)l * (size_t)(4 * C) * C;
        const float *fcb = m->fcb + (size_t)l * (size_t)(4 * C);
        const float *fcprojw = m->fcprojw + (size_t)l * (size_t)C * (4 * C);
        const float *fcprojb = m->fcprojb + (size_t)l * C;

        layernorm_kernel<<<1, 256>>>(m->ln_buf, m->hidden, ln1w, ln1b, C);
        rc = gemm(m, m->qkv_buf, m->ln_buf, qkvw, qkvb, 1, C, 3 * C);
        if (rc) return rc;

        int blocks_c2 = (C + 255) / 256;
        store_kv_kernel<<<blocks_c2, 256>>>(m->kv_cache, m->qkv_buf, l, T_max, (int)pos, C);
        attention_single_kernel<<<NH, bdim, (size_t)bdim * sizeof(float)>>>(
            m->atty_buf, m->scores, m->qkv_buf, m->kv_cache,
            l, T_max, (int)pos, C, NH, hs, scale);

        rc = gemm(m, m->attproj_buf, m->atty_buf, attprojw, attprojb, 1, C, C);
        if (rc) return rc;
        add_inplace_kernel<<<(C + 255) / 256, 256>>>(m->hidden, m->attproj_buf, C);

        layernorm_kernel<<<1, 256>>>(m->ln_buf, m->hidden, ln2w, ln2b, C);
        rc = gemm(m, m->fch_buf, m->ln_buf, fcw, fcb, 1, C, 4 * C);
        if (rc) return rc;
        int n4 = 4 * C;
        gelu_kernel<<<(n4 + 255) / 256, 256>>>(m->gelu_buf, m->fch_buf, n4);
        rc = gemm(m, m->fcproj_buf, m->gelu_buf, fcprojw, fcprojb, 1, 4 * C, C);
        if (rc) return rc;
        add_inplace_kernel<<<(C + 255) / 256, 256>>>(m->hidden, m->fcproj_buf, C);
    }

    layernorm_kernel<<<1, 256>>>(m->ln_buf, m->hidden, m->lnfw, m->lnfb, C);
    rc = gemm(m, m->logits, m->ln_buf, m->wte, nullptr, 1, C, Vp);
    if (rc) return rc;
    softmax_kernel<<<1, 256>>>(m->probs, m->logits, V, Vp);

    cudaError_t err = cudaGetLastError();
    if (err != cudaSuccess) return 1000 + (int)err;
    err = cudaMemcpy(out_probs, m->probs, (size_t)Vp * sizeof(float),
                     cudaMemcpyDeviceToHost);
    if (err != cudaSuccess) return 1000 + (int)err;
    return 0;
}

extern "C" void llm_cuda_destroy(size_t handle) {
    cuda_ctx *m = (cuda_ctx *)handle;
    free_ctx(m);
}
