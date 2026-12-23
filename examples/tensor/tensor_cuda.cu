// tensor_cuda.cu: minimal CUDA backend for examples/tensor/thin.craft.
//
// Correctness-first, naive kernels + C ABI. No cuBLAS, no fused layers;
// every op mirrors the CPU reference in thin.craft. Device buffers are
// opaque size_t handles (pointer values).

#include <cuda_runtime.h>
#include <cstdint>
#include <cmath>

static float* P(size_t h) { return (float*)(uintptr_t)h; }
static size_t H(float* p) { return (size_t)(uintptr_t)p; }

__global__ void k_add(float* out, const float* a, const float* b, int n, int add) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n) return;
    float v = a[i] + b[i];
    out[i] = add ? out[i] + v : v;
}

__global__ void k_add_inplace(float* dst, const float* src, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) dst[i] += src[i];
}

__global__ void k_scale(float* out, const float* a, int n, float s, int add) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n) return;
    float v = a[i] * s;
    out[i] = add ? out[i] + v : v;
}

__global__ void k_matmul(float* out, const float* a, const float* b,
                         int M, int K, int N, int ta, int tb, int add) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= M * N) return;
    int i = idx / N;
    int j = idx % N;
    float acc = 0.0f;
    for (int k = 0; k < K; k++) {
        float av = ta ? a[(size_t)k * M + i] : a[(size_t)i * K + k];
        float bv = tb ? b[(size_t)j * K + k] : b[(size_t)k * N + j];
        acc += av * bv;
    }
    out[idx] = add ? out[idx] + acc : acc;
}

__global__ void k_transpose(float* out, const float* a, int R, int C, int add) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    if (idx >= R * C) return;
    int i = idx / C;
    int j = idx % C;
    int o = j * R + i;
    float v = a[idx];
    out[o] = add ? out[o] + v : v;
}

__device__ float gelu_one(float x) {
    const float c = 0.044715f;
    const float s = 0.7978845608028654f;
    return 0.5f * x * (1.0f + tanhf(s * (x + c * x * x * x)));
}

__global__ void k_gelu(float* out, const float* a, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) out[i] = gelu_one(a[i]);
}

__global__ void k_gelu_bwd(float* out, const float* x, const float* dy, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n) return;
    float v = x[i];
    const float c = 0.044715f;
    const float s = 0.7978845608028654f;
    float u = s * (v + c * v * v * v);
    float t = tanhf(u);
    float du = s * (1.0f + 3.0f * c * v * v);
    float d = 0.5f * (1.0f + t) + 0.5f * v * (1.0f - t * t) * du;
    out[i] += dy[i] * d;
}

__global__ void k_softmax(float* out, const float* a, int M, int N) {
    int r = blockIdx.x * blockDim.x + threadIdx.x;
    if (r >= M) return;
    const float* row = a + (size_t)r * N;
    float* orow = out + (size_t)r * N;
    float mx = row[0];
    for (int j = 1; j < N; j++) mx = fmaxf(mx, row[j]);
    float sum = 0.0f;
    for (int j = 0; j < N; j++) sum += expf(row[j] - mx);
    for (int j = 0; j < N; j++) orow[j] = expf(row[j] - mx) / sum;
}

__global__ void k_softmax_bwd(float* out, const float* y, const float* dy, int M, int N) {
    int r = blockIdx.x * blockDim.x + threadIdx.x;
    if (r >= M) return;
    const float* yr = y + (size_t)r * N;
    const float* dyr = dy + (size_t)r * N;
    float* orow = out + (size_t)r * N;
    float dot = 0.0f;
    for (int j = 0; j < N; j++) dot += dyr[j] * yr[j];
    for (int j = 0; j < N; j++) orow[j] += yr[j] * (dyr[j] - dot);
}

__global__ void k_rmsnorm_fwd(float* out, const float* x, const float* w,
                              int M, int N, float eps) {
    int r = blockIdx.x * blockDim.x + threadIdx.x;
    if (r >= M) return;
    const float* xr = x + (size_t)r * N;
    float* orow = out + (size_t)r * N;
    float ss = 0.0f;
    for (int j = 0; j < N; j++) ss += xr[j] * xr[j];
    float inv = 1.0f / sqrtf(ss / (float)N + eps);
    for (int j = 0; j < N; j++) orow[j] = xr[j] * inv * w[j];
}

__global__ void k_rmsnorm_bwd_dx(float* dx, const float* x, const float* w,
                                 const float* dy, int M, int N, float eps) {
    int r = blockIdx.x * blockDim.x + threadIdx.x;
    if (r >= M) return;
    const float* xr = x + (size_t)r * N;
    const float* dyr = dy + (size_t)r * N;
    float* dxr = dx + (size_t)r * N;
    float ss = 0.0f;
    for (int j = 0; j < N; j++) ss += xr[j] * xr[j];
    float inv = 1.0f / sqrtf(ss / (float)N + eps);
    float inv3 = inv * inv * inv;
    float sum_gx = 0.0f;
    for (int j = 0; j < N; j++) sum_gx += dyr[j] * w[j] * xr[j];
    float inv_n = 1.0f / (float)N;
    for (int j = 0; j < N; j++) {
        float g = dyr[j] * w[j];
        dxr[j] += g * inv - xr[j] * inv3 * sum_gx * inv_n;
    }
}

__global__ void k_rmsnorm_bwd_dw(float* dw, const float* x, const float* w,
                                 const float* dy, int M, int N, float eps) {
    int j = blockIdx.x * blockDim.x + threadIdx.x;
    if (j >= N) return;
    float acc = 0.0f;
    for (int r = 0; r < M; r++) {
        const float* xr = x + (size_t)r * N;
        const float* dyr = dy + (size_t)r * N;
        float ss = 0.0f;
        for (int k = 0; k < N; k++) ss += xr[k] * xr[k];
        float inv = 1.0f / sqrtf(ss / (float)N + eps);
        (void)w;
        acc += dyr[j] * xr[j] * inv;
    }
    dw[j] += acc;
}

__global__ void k_ce_fwd(float* loss, const float* logits, const float* target,
                         int M, int V) {
    if (threadIdx.x != 0 || blockIdx.x != 0) return;
    float total = 0.0f;
    for (int r = 0; r < M; r++) {
        const float* lr = logits + (size_t)r * V;
        const float* tr = target + (size_t)r * V;
        float mx = lr[0];
        for (int j = 1; j < V; j++) mx = fmaxf(mx, lr[j]);
        float sum = 0.0f;
        for (int j = 0; j < V; j++) sum += expf(lr[j] - mx);
        float lse = logf(sum) + mx;
        float tsum = 0.0f;
        float tlogit = 0.0f;
        for (int j = 0; j < V; j++) {
            tsum += tr[j];
            tlogit += tr[j] * lr[j];
        }
        total += (lse * tsum - tlogit) / (float)M;
    }
    loss[0] = total;
}

__global__ void k_ce_bwd(float* out, const float* logits, const float* target,
                         int M, int V) {
    int r = blockIdx.x * blockDim.x + threadIdx.x;
    if (r >= M) return;
    const float* lr = logits + (size_t)r * V;
    const float* tr = target + (size_t)r * V;
    float* orow = out + (size_t)r * V;
    float mx = lr[0];
    for (int j = 1; j < V; j++) mx = fmaxf(mx, lr[j]);
    float sum = 0.0f;
    for (int j = 0; j < V; j++) sum += expf(lr[j] - mx);
    for (int j = 0; j < V; j++) {
        float p = expf(lr[j] - mx) / sum;
        orow[j] += (p - tr[j]) / (float)M;
    }
}

__global__ void k_fill(float* p, int n, float v) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) p[i] = v;
}

__global__ void k_adamw(float* p, const float* g, float* m, float* v, int n,
                        float lr, float b1, float b2, float eps, float wd,
                        int step) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i >= n) return;
    float gi = g[i];
    float mi = b1 * m[i] + (1.0f - b1) * gi;
    float vi = b2 * v[i] + (1.0f - b2) * gi * gi;
    m[i] = mi;
    v[i] = vi;
    float b1t = powf(b1, (float)step);
    float b2t = powf(b2, (float)step);
    float mhat = mi / (1.0f - b1t);
    float vhat = vi / (1.0f - b2t);
    p[i] = p[i] - lr * (mhat / (sqrtf(vhat) + eps) + wd * p[i]);
}

extern "C" {

size_t tensor_cuda_alloc(size_t n) {
    float* p = nullptr;
    if (cudaMalloc((void**)&p, n * sizeof(float)) != cudaSuccess) return 0;
    cudaMemset(p, 0, n * sizeof(float));
    return H(p);
}

void tensor_cuda_free(size_t h) {
    if (h != 0) cudaFree(P(h));
}

void tensor_cuda_upload(size_t h, const float* src, size_t n) {
    cudaMemcpy(P(h), src, n * sizeof(float), cudaMemcpyHostToDevice);
}

void tensor_cuda_download(size_t h, float* dst, size_t n) {
    cudaMemcpy(dst, P(h), n * sizeof(float), cudaMemcpyDeviceToHost);
}

void tensor_cuda_zero(size_t h, size_t n) {
    cudaMemset(P(h), 0, n * sizeof(float));
}
void tensor_cuda_fill(size_t h, size_t n, float v) {
    int N = (int)n;
    k_fill<<<(N + 255) / 256, 256>>>(P(h), N, v);
}


void tensor_cuda_add(size_t out, size_t a, size_t b, size_t n, uint32_t add) {
    int N = (int)n;
    k_add<<<(N + 255) / 256, 256>>>(P(out), P(a), P(b), N, (int)add);
}

void tensor_cuda_add_inplace(size_t dst, size_t src, size_t n) {
    int N = (int)n;
    k_add_inplace<<<(N + 255) / 256, 256>>>(P(dst), P(src), N);
}

void tensor_cuda_scale(size_t out, size_t a, size_t n, float s, uint32_t add) {
    int N = (int)n;
    k_scale<<<(N + 255) / 256, 256>>>(P(out), P(a), N, s, (int)add);
}

void tensor_cuda_matmul(size_t out, size_t a, size_t b, size_t M, size_t K, size_t N,
                      uint32_t ta, uint32_t tb, uint32_t add) {
    int total = (int)(M * N);
    k_matmul<<<(total + 255) / 256, 256>>>(P(out), P(a), P(b), (int)M, (int)K, (int)N,
                                            (int)ta, (int)tb, (int)add);
}

void tensor_cuda_transpose(size_t out, size_t a, size_t R, size_t C, uint32_t add) {
    int total = (int)(R * C);
    k_transpose<<<(total + 255) / 256, 256>>>(P(out), P(a), (int)R, (int)C, (int)add);
}

void tensor_cuda_gelu(size_t out, size_t a, size_t n) {
    int N = (int)n;
    k_gelu<<<(N + 255) / 256, 256>>>(P(out), P(a), N);
}

void tensor_cuda_gelu_bwd(size_t out, size_t x, size_t dy, size_t n) {
    int N = (int)n;
    k_gelu_bwd<<<(N + 255) / 256, 256>>>(P(out), P(x), P(dy), N);
}

void tensor_cuda_softmax(size_t out, size_t a, size_t M, size_t N) {
    int rows = (int)M;
    k_softmax<<<(rows + 255) / 256, 256>>>(P(out), P(a), rows, (int)N);
}

void tensor_cuda_softmax_bwd(size_t out, size_t y, size_t dy, size_t M, size_t N) {
    int rows = (int)M;
    k_softmax_bwd<<<(rows + 255) / 256, 256>>>(P(out), P(y), P(dy), rows, (int)N);
}

void tensor_cuda_rmsnorm_fwd(size_t out, size_t x, size_t w, size_t M, size_t N, float eps) {
    int rows = (int)M;
    k_rmsnorm_fwd<<<(rows + 255) / 256, 256>>>(P(out), P(x), P(w), rows, (int)N, eps);
}

void tensor_cuda_rmsnorm_bwd(size_t dx, size_t dw, size_t x, size_t w, size_t dy,
                           size_t M, size_t N, float eps) {
    int rows = (int)M;
    int cols = (int)N;
    k_rmsnorm_bwd_dx<<<(rows + 255) / 256, 256>>>(P(dx), P(x), P(w), P(dy), rows, cols, eps);
    k_rmsnorm_bwd_dw<<<(cols + 255) / 256, 256>>>(P(dw), P(x), P(w), P(dy), rows, cols, eps);
}

void tensor_cuda_ce_fwd(size_t loss, size_t logits, size_t target, size_t M, size_t V) {
    k_ce_fwd<<<1, 1>>>(P(loss), P(logits), P(target), (int)M, (int)V);
}

void tensor_cuda_ce_bwd(size_t out, size_t logits, size_t target, size_t M, size_t V) {
    int rows = (int)M;
    k_ce_bwd<<<(rows + 255) / 256, 256>>>(P(out), P(logits), P(target), rows, (int)V);
}

void tensor_cuda_adamw_step(size_t p, size_t g, size_t m, size_t v, size_t n,
                          float lr, float b1, float b2, float eps, float wd, size_t step) {
    int N = (int)n;
    k_adamw<<<(N + 255) / 256, 256>>>(P(p), P(g), P(m), P(v), N, lr, b1, b2, eps, wd,
                                      (int)step);
}

} // extern "C"
