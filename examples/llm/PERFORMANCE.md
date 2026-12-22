# GPT-2 inference benchmark: llm.c vs llm.craft with and without KV cache

This report replaces the old compiler-improvement notes now that the Craft
structured-CFG, bounds-check elimination and SIMD changes are implemented.
It compares the reference `refs/llm.c/train_gpt2.c` sampler with the Craft
implementations in this directory:

- `llm.craft` with `--no-kv-cache`: recomputes the full `B=1,T=num_tokens`
  sequence each step, matching `train_gpt2.c`'s reference sampler.
- `llm.craft` (default): KV-cache single-token decode.
- `llm_cuda.craft`: CUDA + cuBLAS decode with a KV cache.

## Environment and model

- Model: GPT-2 124M fp32 (`gpt2_124M.bin`, version 3)
- Tokenizer: `gpt2_tokenizer.bin`
- Model files location: `refs/llm.c/model` (see `download_model.sh`)
- CPU builds: `craft build --target linux-x86_64 --release` (release defaults
  to `-O2`), reference C built with `gcc -O2`; single-threaded, no OpenMP
- GPU build: `examples/llm/build_cuda.sh` (nvcc + cuBLAS, RTX 4090, CUDA 13.5)
- Each generation run includes process startup, model load/upload, and token
  decoding; timings are wall-clock means over five runs unless noted.
- Seeds: 1337, 42, 1, 2024, 7; 16 generated tokens per run.

## Commands

```sh
sh examples/llm/download_model.sh
MODEL=refs/llm.c/model/gpt2_124M.bin
TOK=refs/llm.c/model/gpt2_tokenizer.bin
STATE=refs/llm.c/model/gpt2_124M_debug_state.bin

compiler/build/craft build --target linux-x86_64 --release \
    --build-dir /tmp/llm-build examples/llm/llm.craft -o /tmp/llm
/tmp/llm check "$MODEL" "$STATE"
/tmp/llm generate "$MODEL" "$TOK" 16 1337
/tmp/llm generate --no-kv-cache "$MODEL" "$TOK" 16 1337

sh examples/llm/build_cuda.sh /tmp/llm_cuda
/tmp/llm_cuda generate "$MODEL" "$TOK" 16 1337
```

## Correctness

- CPU `llm check` (debug-state logits/loss vs the PyTorch reference):
  `OK (LOGITS), max_diff = 0.001373`, `LOSS OK: actual=5.269890
  expected=5.270009`, `overall okay: 1`; ~4.5 s.
- CPU generation (`--no-kv-cache` and default KV-cache) matched the reference
  `llm.c` output byte-for-byte for all 5 seeds.
- CUDA vs CPU next-token probabilities agree to ~3.9e-6 max absolute
  difference (cuBLAS/GPU math order and device transcendental functions differ
  slightly from strict scalar CPU operations). Two of the five seeds produced
  byte-identical 16-token output; the other three can hit a cumulative-sampling
  boundary slightly differently. Generated text remains coherent GPT-2 output.

## 16-token generation, 5 seeds

Times are in seconds; lower is better. `--no-kv-cache` is apples-to-apples with
the `llm.c` recompute sampler.

| Seed | `llm.c` recompute | `llm.craft` CPU no-KV | `llm.craft` CPU KV cache | `llm_cuda` | CPU output match | CUDA output match |
|---:|---:|---:|---:|---:|:---:|:---:|
| 1337 | 6.631 | 4.093 | 0.935 | 0.427 | yes | yes |
| 42 | 6.603 | 4.004 | 0.908 | 0.463 | yes | no* |
| 1 | 6.591 | 4.081 | 0.912 | 0.421 | yes | yes |
| 2024 | 6.543 | 4.033 | 0.928 | 0.406 | yes | no* |
| 7 | 6.481 | 4.018 | 0.913 | 0.389 | yes | no* |
| **Mean** | **6.570** | **4.046** | **0.919** | **0.421** | **5/5** | **2/5** |

\* CUDA divergence is at a sampling boundary caused by ~1e-6-level floating
point differences, not a forward-pass failure.

Summary ratios:

- **Craft CPU no-KV vs `llm.c`**: 4.046 s vs 6.570 s — Craft is **1.62×
  faster** with the identical recompute algorithm (new compiler + SIMD vector
  kernels).
- **KV cache vs no-KV (same Craft CPU binary)**: 0.919 s vs 4.046 s — **4.40×
  faster**.
- **CPU KV cache vs `llm.c`**: **7.15× faster**.
- **CUDA vs CPU KV cache**: 0.421 s vs 0.919 s — **2.18× faster** end-to-end
  (including the 475 MB checkpoint load/upload); CUDA vs `llm.c`: **15.6×**.

## 64-token generation (seed 1337)

| Implementation | Time |
|---|---:|
| `llm.craft` CPU KV cache | 2.975 s |
| `llm_cuda` GPU KV cache | 0.442 s |

CUDA is ~6.7× faster than CPU at 64 tokens. Without a KV cache the 64-token
run recomputes all 64 positions on every token; earlier measurements of that
quadratic path took >100 s before the compiler/SIMD improvements, and the
`--no-kv-cache` path remains the apples-to-apples reference implementation.

## Conclusion

- The Craft compiler improvements (structured control flow, bounds-check
  elimination/hoisting, and `vec(f32,8)` kernels) put Craft **ahead of the C
  reference** on the same CPU recompute algorithm (~1.6× faster).
- KV caching is the dominant algorithmic speedup for generation (~4.4× at 16
  tokens, growing with output length because work drops from O(N²) to O(N)).
- The CUDA backend adds another ~2× end-to-end over CPU KV at 16 tokens and
  ~6.7× at 64 tokens, with small FP-order differences visible only at
  stochastic sampling boundaries.
