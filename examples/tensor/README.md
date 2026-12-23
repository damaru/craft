# Minimal tensor / autograd / nn reference (Craft)

A correctness-first reference implementation of the core training stack in
Craft, with CPU and CUDA backends. It is deliberately minimal: a flat tape of
2-D `f32` tensors, hand-written backward for every op, a tiny one-head causal
transformer, AdamW, and naive kernels for both devices.

This is **not** Qwen4-35B-A3B and has no performance ambition. It exists as a
small, readable oracle for the pieces an eventual training library needs:
tape-based reverse-mode autograd, fused norm/softmax/GELU/cross-entropy
backward, an attention block built from the same primitives, optimizer state,
and a matching CUDA kernel for every CPU op.

## Files

| File | Purpose |
|---|---|
| `tensor.craft` | Tensor tape, CPU kernels, autograd, optimizer state, CUDA FFI dispatch |
| `nn.craft` | Tiny dense transformer app, checkpointing, gradcheck/optest/parity/graph CLI; imports `tensor.craft` |
| `tensor_cuda.cu` | Naive CUDA kernels + C ABI (`extern "C"`), linked with `nvcc` |
| `build_tensor.sh` | Compiles `tensor_cuda.cu` with `nvcc` and builds `nn.craft` with `craft` |

The earlier uncompiled Q205 strided-view sketch that lived in `tensor.craft`
was replaced by this tensor/autograd module.

The CUDA integration follows the same pattern as `examples/llm`: host logic and
the training loop are safe Craft; device kernels live in a `.cu` file compiled
by `nvcc` and called through a small `extern "C"` boundary.

## Build and run

Requires the Craft compiler at `compiler/build/craft` and CUDA at `$CUDA_HOME`
(default `/opt/cuda`).

```sh
sh examples/tensor/build_tensor.sh        # -> examples/tensor/nn
```

Commands:

```sh
examples/tensor/nn cpu [ckpt]             # 100 steps CPU (eager); optionally save
examples/tensor/nn cuda [ckpt]            # same run on CUDA (eager); optionally save
examples/tensor/nn cpu-graph [ckpt]       # same training through graph+execute
examples/tensor/nn cuda-graph [ckpt]      # same on CUDA
examples/tensor/nn graph                  # eager vs deferred graph parity, CPU+CUDA
examples/tensor/nn load <ckpt>            # load checkpoint, report loss on CPU
examples/tensor/nn saveload [ckpt]        # CPU/CUDA save+load roundtrip self-test
examples/tensor/nn parity                 # CPU vs CUDA final loss, identical init/data
examples/tensor/nn gradcheck              # finite-difference check on the model (CPU)
examples/tensor/nn optest                 # per-op finite-difference backward checks
```

## Checkpoints

Checkpoints are a small little-endian binary format:

```text
"TENS" | version u32 (1) | V,T,C,F,L u32 | n_params u32
per parameter: rows u32 | cols u32 | rows*cols IEEE-754 f32 bits
```

Parameters are written in `collect_params()` order (`wte`, `wpe`, each layer's
`ln1,wq,wk,wv,wo,ln2,w1,w2`, then `lnf`, `head`). `save_model` downloads
device parameters on CUDA; `load_model` uploads them and validates the magic,
version, config, parameter count, shapes, and trailing bytes. `saveload`
trains on CPU and CUDA, saves/loads across both backends, and checks the loss
matches.

Run from anywhere; `build_tensor.sh` changes into its own directory to find the
sources and remove the temporary nvcc object.

## What is implemented

**Tensor tape** (`Ctx`): a `Vec(Node)` where each node holds shape `(rows, cols)`,
an owning host buffer and/or CUDA handle, its gradient buffer, parent ids, an op
tag, and `req` (whether gradients flow). Up to two parents per node. Leaves with
`req=true` are registered as parameters.

### Execution modes

`Ctx` supports two modes over the same tape and op implementations:

- **Eager** (`Ctx.new(use_cuda)`): each `op_*` immediately launches/executes its
  forward kernel, then records the node on the autograd tape.
- **Graph + execute** (`Ctx.new_graph(use_cuda)`): `op_*` only records nodes
  and allocates their buffers; no kernel runs. `Ctx.pending_forward()` counts
  recorded-but-unrun ops, and `Ctx.execute()` walks pending nodes in creation
  order and runs the forward kernels. `Ctx.backward(loss)` and
  `Ctx.read_scalar(id)` auto-execute any pending forward graph first. Backward
  remains a reverse sweep over the same recorded nodes.

For intuitive app code, `tensor.craft` exports a compile-time macro:

```craft
const loss = tensor.graph(ctx, forward(^ctx, &m, tokens, targets, pos, mask));
```

`tensor.graph` saves the context's mode, turns on capture, evaluates the
expression (recording the graph), calls `execute()`, restores the previous
mode, and returns the expression result. `nn.craft` uses the same `forward`
function for eager and graph modes (`nn cpu` vs `nn cpu-graph`); `nn graph`
verifies identical losses and parameter gradients between both modes on CPU
and CUDA, and that graph mode really defers kernels until `execute()`.

**Ops** (forward and backward):

- `add` and `scale` (`C*s`), `matmul` (with transpose flags on raw calls)
- `transpose`
- row-wise `softmax` (stable max-subtracted)
- `gelu` (tanh approximation)
- `rmsnorm` (weight only, `eps = 1e-5`)
- `cross_entropy` over a one-hot target matrix, averaged over rows
- leaves: zero, constant fill, uniform random, identity, one-hot, additive
  causal mask

Backward is a reverse sweep over the tape. Contributions accumulate (`+=`) into
parent gradients, so fan-out in the graph is handled. Unused/constant nodes have
`req=false` and are skipped. One known limitation: `rmsnorm` backward requires
both input and weight to require gradients.

**Model**: single sequence (`B=1`), single attention head, `C` hidden, `F` MLP.
Token one-hot times `wte` plus position one-hot times `wpe`; per layer RMSNorm →
Q/K/V → scaled dot-product attention with additive causal mask → softmax →
output projection → residual; RMSNorm → GELU MLP → residual. Final RMSNorm, LM
head, cross-entropy. Every linear layer is a `matmul`, so all of it is covered
by gradient checks.

**Optimizer**: AdamW with bias correction, weight decay, per-parameter state,
host or device buffers. Default run: `V=16, T=8, C=16, F=32, L=2`, 100 steps,
`lr=0.001`, on one fixed synthetic sequence (next-token prediction). Loss goes
from ~2.88 to ~0.71; the same numbers on CPU and CUDA.

## Validation

Observed on this checkout (RTX 4090, CUDA 13.5):

- `optest`: all per-op relative errors `< 4e-4` (matmul, rmsnorm, softmax,
  gelu, transpose, add, scale, ce).
- `gradcheck`: model parameter relative errors `< 8e-4`.
- `parity`: CPU vs CUDA final loss after 10 steps differs by `~0` printed
  precision (`1e-6`-ish); 100-step CPU/CUDA runs finish at `0.713315` /
  `0.713314` (post-update loss).
- `graph`: pending `40` recorded ops before `execute()`, `40` ran, `0` pending
  after; eager vs graph loss and gradient max difference `0.000000` on both
  CPU and CUDA. `nn cpu-graph` / `nn cuda-graph` match eager final losses.
- `cpu` / `cuda`: loss decreases monotonically from 2.8777; post-update final
  loss is `0.713315` / `0.713314`.
- `saveload`: coupled CPU/CUDA save+load roundtrips report `diff 0.000000`;
  `load` reproduces the saved model's loss exactly on the CPU path.
- Learning rates around `0.01` are unstable on this tiny model; `0.001` is
  used.

## Deliberate omissions / next steps

- Shapes are 2-D only; no views/strides, batching, dtypes (bf16/fp16), or
  broadcasting.
- Ops are far from ATen parity; the ones present are those a dense transformer
  block needs. No conv, MoE, linear attention (Gated DeltaNet), sparse
  attention/indexer, GQA/KV-cache, hyper-connections, PLE, or MTP.
- Kernels are naive (one global/thread per output or per row); CUDA uses no
  cuBLAS/cuDNN. Replacing matmul/attention with library kernels is the first
  performance step and does not change the tape API.
- No tokenizer or pretrained weights; checkpoints contain only this tiny
  model's parameters and config.
- No `unsafe` in the model/training layer beyond the FFI allocator boundary
  and pointer kernels in `tensor.craft`; the training loop itself only calls
  tape methods.
