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

## Craft tokenizer (`tokenizer.craft`)

`tokenizer.craft` loads the same `gpt2_tokenizer.bin` file used by
`examples/llm` (magic `20240328`, version 2, length-prefixed token bytes) and
exposes:

- `tok.load(path)`
- `Tokenizer.decode(id)`, `Tokenizer.decode_into(tokens, out)`,
  `Tokenizer.decode_bytes(tokens)` — exact token-table decoding
- `Tokenizer.encode(text)` — GPT-2 byte-level BPE:
  1. split text with the GPT-2 pre-tokenizer pattern
     (`'s|'t|'re|'ve|'m|'ll|'d| ?\p{L}+| ?\p{N}+| ?[^\s\p{L}\p{N}]+|\s+(?!\S)|\s+`),
  2. start each piece from its single-byte token ids,
  3. repeatedly merge the adjacent pair whose concatenated bytes exist in the
     token table with the lowest token id/rank (the same algorithm tiktoken
     uses; token ids in `gpt2_tokenizer.bin` are the BPE ranks themselves, so
     no separate merge table is needed),
  4. recognize the `<|endoftext|>` special token as the EOT id.

ASCII pre-tokenization is exact; non-ASCII letters/numbers use broad Unicode
ranges. Verified against canonical GPT-2 token ids: `Hello world` ->
`[15496, 995]`, `Hello, world!` -> `[15496, 11, 995, 0]`.

```craft
use tok = include("tokenizer.craft");
const t = tok.load("refs/llm.c/model/gpt2_tokenizer.bin");
const ids = t.encode("Craft is a systems language.");
const bytes = t.decode_bytes(ids[..]);
```

## LLM training examples (`llm-train.craft`, CUDA backend)

`llm-train.craft` is a standalone CPU fp32 port of `refs/llm.c/train_gpt2.c` for
the GPT-2 version-3 checkpoint format used by `examples/llm`. It loads the
same model files, trains with AdamW, and writes a new version-3 checkpoint
that `examples/llm` can load and generate from. It is independent of the thin
tensor library and uses the same explicit forward/backward kernels as
`examples/llm/llm.craft`.

### Build and dataset

```sh
sh examples/tensor/build_llm_train.sh
# -> examples/tensor/llm-train and examples/tensor/make_tokens
sh examples/tensor/data/rebuild.sh
```

`examples/tensor/data/` contains the synthetic Craft-facts dataset and held-out
prompt/Q&A shards (see `examples/tensor/data/README.md`).

### CPU training, evaluation, and prompt generation

```sh
# train (B=1 T=32; 60 steps took ~12 min on this CPU)
examples/tensor/llm-train refs/llm.c/model/gpt2_124M.bin \
    /tmp/craft_facts_model.bin examples/tensor/data/craft_facts.bin \
    60 1 32 5e-4

# average held-out Q&A loss
examples/tensor/llm-train eval /tmp/craft_facts_model.bin \
    examples/tensor/data/heldout_facts.bin 1 16

# greedy prompt completion
examples/tensor/llm-train generate /tmp/craft_facts_model.bin \
    refs/llm.c/model/gpt2_tokenizer.bin \
    $'Q: What command runs the compiler test suite?\nA:' 24
```

Earlier CPU demo (60 steps, `B=1 T=32 lr=5e-4`, pre-BPE shard snapshot):
held-out facts loss dropped from `4.653` to `2.032`, train avg loss `3.52` ->
`1.91`, ending at `0.971`. Re-run the commands above after regenerating the
shards with the current BPE tokenizer for exact current numbers; CPU training
takes roughly 12 min for 60 steps on one core.

### CUDA training backend (`llm_train_cuda.cu` + `llm-train-cuda.craft`)

`llm-train-cuda` loads the same GPT-2 checkpoint and token shard, runs
forward/backward with cuBLAS + CUDA kernels, AdamW, and saves the same
version-3 checkpoint. Build with nvcc + cuBLAS (same FFI pattern as
`examples/llm`):

```sh
sh examples/tensor/build_llm_train_cuda.sh   # -> examples/tensor/llm-train-cuda
examples/tensor/llm-train-cuda refs/llm.c/model/gpt2_124M.bin \
    /tmp/craft_facts_model_gpu.bin examples/tensor/data/craft_facts.bin \
    1000 1 32 3e-4
```

Observed on RTX 4090 / CUDA 13.5 after regenerating the shards with the
canonical BPE tokenizer: 1000 steps at `B=1 T=32` took `27.35 s` (including
load/save); training loss avg dropped from `2.12` (steps 0-99) to `0.386`
(steps 600-999), ending at `0.242`. Held-out facts loss was `1.654` vs
`4.335` for base `gpt2_124M.bin` (`T=16`), and prompt completions were:

```text
Q: What does comptime fn define?
A: comptime fn defines a compile-time function that is used as a macro.

Q: What kind of string is String?
A: str is a byte string slice and String is an owned growable string.

Q: What command runs the compiler test suite?
A: make -C compiler test runs the compiler test suite.
```

`llm-train` also supports `generate <model> <tokenizer> <prompt> [max_new]`
(greedy decode) and `eval <model> <tokens.bin> [B] [T]` as used above.
`llm-train-cuda` supports the same `generate` subcommand on GPU:

```sh
examples/tensor/llm-train-cuda generate /tmp/craft_facts_model_gpu.bin \
    refs/llm.c/model/gpt2_tokenizer.bin \
    $'Q: What does comptime fn define?\nA:' 24
```

It reuses the CUDA forward kernels (cuBLAS + attention/LN/GELU/softmax) and
greedy-decodes the prompt on the device, matching the CPU `generate` output.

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
