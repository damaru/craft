# SafeC performance improvements (bounds checks, emitted C, SIMD)

This document records the compiler/codegen work that would close the remaining
SafeC-vs-C gap on hot numerical kernels, using `examples/llm/llm.sc` (GPT-2
inference) as the benchmark.  It covers items 2, 3, and 5 from the
performance review:

2. Bounds-check elimination and hoisting
3. Generated control flow and arithmetic emission
5. SIMD vector types and their lowering

## Current baseline

`examples/llm/llm.sc` is 100% safe SafeC: no `unsafe`, no `cinclude`, no raw
pointers.  It now uses `std/vec` owned buffers with slice range views
(`v[..]`, `^v[..]`), a tiled matmul matching `refs/llm.c`, and a KV cache for
generation.  Measured on this machine (GPT-2 124M, `gcc -O2`):

| Workload | `llm.sc` |
|---|---:|
| `llm check` (`B=4,T=64`, full forward + debug-state comparison) | 7.7 s |
| `llm generate ... 16 1337` | 1.1 s |
| `llm generate ... 64 1337` | 3.7 s |

For reference, at the same `-O2`, a C harness loading `gpt2_124M.bin` and
running the `B=4,T=64` forward takes ~6.7 s; on the earlier naive-matmul,
no-KV-cache version of `llm.sc`, `check` was 13.9 s, 16-token generation was
7.6 s and 64-token generation was 113 s.  Optimizing the C compiler invocation
alone (`-O0` to `-O2`) was a ~9x change, and `--release` now defaults the
emitted C compile to `-O2` in the driver.

These numbers are the end-to-end product of the algorithm improvements in
`llm.sc` plus whatever the C compiler can recover from the emitted C.  The
remaining SafeC-specific cost is visible in the generated C: every slice access
still carries a compare-and-trap, and the SIR backend emits basic-block
`switch`/`goto` code and wide integer casts.

## 2. Bounds-check elimination and hoisting

### What the compiler emits today

`compiler/src/lower/chelp_index.c` emits one helper per index integer kind.
For a `usize` index into a slice, the emitted C is:

```c
static inline size_t sc_H5indexGP5usizeE(size_t i, size_t n,
                                         const char *file, unsigned line, unsigned col)
{
    if ((uint64_t)i >= (uint64_t)n)
        sc_trap_bounds(file, line, col, sc_val_u((uint64_t)i), (uint64_t)n);
    return (size_t)i;
}
```

Every access calls this inline helper.  For example, the matmul inner loop in
`/tmp/llm-build/llm.c` is:

```c
val = val + inp_2_r[
    sc_H5indexGP5usizeE(in_row + i, inp_2.len, sc_H4file, 514u, 45u)
] * weight_3_r[
    sc_H5indexGP5usizeE(w_row + i, weight_3.len, sc_H4file, 514u, 45u)
];
```

That is two bounds compares, two conditional branches, and two `uint64_t`
conversions **per multiply-add**.  The trap is already declared
`SC_NORETURN` (`compiler/runtime/include/safec_trap.h`), so the branch is
correctly one-sided, but the compiler has no proof that `i` stays in range and
cannot legally elide the checks.  The checks also block GCC's vectorizer and
loop unrolling.

Range views (`compiler/src/lower/emit_rv_slice.c`) emit a separate
`sc_H5range(lo, hi, len, ...)` with three checks (`lo <= len`, `hi <= len`,
`lo <= hi`).  That is reasonable once per view, but the resulting slice still
carries the same per-element checks in the hot loop.

### Recommended passes

Implement bounds-check elimination at the SIR/emitter boundary, where index
expressions are still structured and source locations are available:

1. **Prove simple induction loops.**  Recognize a loop of the form
   `for i in 0..n` or `while i < n { ...; i += 1; }` with an unsigned index
   starting at 0 and compare `s[i]` where `i` is the induction variable and the
   loop bound is `s.len` (or a value statically known to be `<= s.len`).  The
   access `s[i]` is then in range on every iteration; emit the unchecked load
   or store.  Because `usize` wrapping is possible only if the counter reaches
   `SIZE_MAX`, require an unsigned counter and a bound no larger than
   `SIZE_MAX` (all `usize` bounds satisfy this in the loop's own comparison).
   Keep the negative check for signed indices; do not apply this to a signed
   induction variable unless the bound is proven non-negative.

2. **Hoist base + extent checks.**  For a loop `for i in 0..count` accessing
   `s[base + i]`, emit one guard before the loop:
   `if (base > s.len || count > s.len - base) trap(...);`
   (written with the subtraction after the first bound check so it cannot wrap)
   and then use unchecked access inside.  This covers the common tiled matmul
   pattern (`in_row + i`, `w_row + i`, `bt * C + i`) without needing a full
   range analysis.  The guard can be combined with the loop's entry check.

3. **Prove row extents once per outer iteration.**  In the tiled matmul,
   `in_row = bt * C` with `bt < B*T` and `inp.len >= B*T*C`.  If the compiler
   can use the slice's length invariant from the call site, or an explicit
   `requires`/`ensures` contract on the kernel, it can discharge
   `in_row + C <= inp.len` and `w_row + C <= weight.len` once per `o` rather
   than per element.  Initially a pragmatic intrinsic/attribute for
   compiler-internal loops or a small verify pass is enough; users should not
   need `unsafe`.

4. **Merge checks for repeated views.**  Two accesses to the same slice in one
   statement (the matmul expression above) can share one `len` load and one
   range proof; avoid emitting one helper call per operand when the SIR already
   has a dominating check.  The helper should be marked `cold` on the trap
   path (`__attribute__((cold))` in `SC_NORETURN` or a separate
   `SC_COLD_NORETURN` macro) and followed by `__builtin_unreachable()` on
   GCC/Clang to keep the hot path tight.

5. **Preserve trap semantics.**  Hoisting changes which source location a trap
   reports for an out-of-bounds program.  For checks proven statically
   in-bounds this cannot be observed.  For hoisted guards, report the guard's
   source location (the loop header or the view site) and document that
   bounds traps from a hoisted guard name the guard; `err_*` conformance tests
   that assert an exact trap line should either keep an un-hoisted access or
   assert the guard line.  Never change the *fact* that an out-of-bounds access
   traps, and never hoist across a call that could mutate the slice length
   (for a shared slice the length is immutable, so this is safe; for
   `slice_mut` the length cannot change without a mutable alias, which the
   borrow checker forbids).

6. **Use a checked/unchecked SIR distinction.**  Add a checked-index rvalue or
   a `checked` flag to the existing index operation so the emitter can choose
   between `s[i]` and an unchecked tail expression without exposing
   `get_unchecked` to safe user code.  Lowering uses the checked form
   everywhere except after a proof pass.  `--f-disable-boundscheck` remains the
   global escape hatch, and the obligation report must record how many checks
   were elided (and that the semantics are still checked).

**Expected win:** the matmul, attention dot-product, layernorm and GELU loops
currently spend a large fraction of their instructions on redundant bound
checks and lose auto-vectorization.  Eliminating the checks in these four
kernel loops should remove most of the remaining ~1.5-2x gap to C on the
forward pass.

## 3. Generated control flow and arithmetic

### What the compiler emits today

The SIR emitter prints a CFG of basic blocks.  A simple `while (i < C)` loop
becomes:

```c
sc_bb9: ;
    tmp_19 = ((bool)((i) < (C_8)));
    switch ((int)(tmp_19)) {
    case 1: goto sc_bb10;
    default: goto sc_bb11;
    }
sc_bb10: ;
    /* body */
    tmp_24 = ((size_t)((uint64_t)(i) + (uint64_t)(((size_t)1ull))));
    i = tmp_24;
    goto sc_bb9;
sc_bb11: ;
```

Similarly, every `if` is a `switch ((int)(tmp))`, every `usize` addition is
written as `(size_t)((uint64_t)(a) + (uint64_t)(b))`, and each subexpression
gets a `tmp_N` temporary with a `{0}` initializer.  GCC `-O2` folds most of
this, but the emitted C is much larger than needed, and the `goto`/`switch`
shape makes loop analysis (induction variables, trip counts, vectorization)
harder than a structured loop.  This directly interacts with item 2: the
easier the loop is for GCC to recognize, the more likely it is to remove
redundant checks and vectorize after they are elided.

### Recommended changes

1. **Restructure reducible CFGs back into structured C.**  The SIR is generated
   from structured AST nodes, so most CFGs are reducible.  Add a structuring
   pass in the emitter (or preserve the original `if`/`while`/`for` nodes in
   SIR) and emit `if (cond) { ... } else { ... }`, `while (cond) { ... }`, and
   `for (i = 0; i < n; i++) { ... }` instead of `switch`/`goto`.  Keep the CFG
   path for irreducible control flow (explicit `goto`, `select`, abrupt
   `defer`/drops).  This single change gives GCC canonical loop nests and
   removes the switch table in every branch.

2. **Emit boolean conditions as conditions.**  Do not materialize a `bool` into
   `tmp = (bool)(...)` and then `switch ((int)tmp)`; emit the comparison
   directly: `if (i < C)`.  The same applies to short-circuit `&&`/`||`, where
   the structured form guarantees the same sequencing and trap order.

3. **Drop redundant wide casts for unsigned types.**  `usize` maps to C's
   `size_t`, and `size_t` arithmetic already wraps modulo `2^N`.  For
   `usize`/`isize` (C `size_t`/`ptrdiff_t`) and fixed-width unsigned types on
   platforms where the C type has the same width, `(uint64_t)a + (uint64_t)b`
   followed by a cast back is redundant; emit `a + b`.  Keep the casts where
   C integer promotion would change the width (for example `u8`/`u16` promote
   to `int`), and keep the union/cast dance for signed fixed-width operations
   because signed overflow is UB in C99.  This also cuts code size in the
   generated C by a large factor.

4. **Reduce temporaries and initializers.**  Inline single-use temporaries and
   avoid `T tmp = {0};` for values immediately overwritten.  SSA form already
   knows single-use defs; a peephole over the emitted statements can remove
   the dead copies.  Keep the `#line` directives and trap locations for
   diagnostics.

5. **Specialize for-loop increments.**  Lower `for i in lo..hi` and
   `while i < n { ... i += 1; }` to C `for (i = lo; i < n; i++)` when the
   increment is unconditional and the loop has no `continue`-path side effects
   that change it.  This gives GCC an induction variable it can analyze for
   item 2 and for unrolling.

6. **Keep the strict-FP contract.**  Structure changes must not add FP
   reassociation; the driver already passes `-ffp-contract=off` and rejects
   `-Ofast`/`-ffast-math` with E409.  Keep that behavior; vectorization is safe
   when it preserves the per-element operation order (or uses explicitly
   ordered reductions like `reduce_add_ordered`).

**Expected win:** smaller emitted C, faster `safec build` on large units, and
GCC can apply induction-variable + bounds-check elimination passes that it
currently cannot see through `goto`/`switch` CFGs.

## 5. SIMD vector types and lowering

SafeC already specifies builtin `vec(T, N)` and `mask(N)` with lane-wise
operations (Q202), implemented in `compiler/src/lower/ctype_vec.c`,
`compiler/src/lower/emit_vec.c`, `compiler/src/lower/intrin_vec.c`, and
`compiler/src/sema/vec_ops.c`.  Two lowering modes exist:

- `--simd=portable`: `vec(T,N)` is a struct with a `T lane[N]` array and every
  operation is a small C loop.
- `--simd=vector_size`: `vec(T,N)` uses GCC/Clang
  `__attribute__((vector_size(N * sizeof(T))))`; arithmetic, bitwise and unary
  operations use native vector operators, while comparisons and masks are
  converted lane-by-lane to the portable byte mask representation.

### Gaps and improvements

1. **Vectorize the LLM hot loops with the existing type.**  The natural next
   step in `examples/llm/llm.sc` is to express GELU, residual adds, layernorm
   reductions, and the matmul inner loop over `vec(f32, 8)` lanes (or `[8]`
   chunks converted with `vec.load`/`vec.store`).  Check that `vec.load` /
   `vec.store` and `fma` lower to direct loads/stores/FMAs under
   `--simd=vector_size`; `intrin_vec.c` currently emits these methods, and the
   safe checked `load`/`store` must keep the slice bounds check once per
   vector (the check covers all lanes; do not emit one check per lane).

2. **Make `--simd=vector_size` the default on capable targets.**  The target
   files (`compiler/targets/linux-x86_64.target`, `linux-aarch64.target`)
   currently do not select it; portable struct loops leave performance on the
   table.  Either default GCC/Clang hosted presets to `vector_size` or add a
   target key and document it.  Preserve the portable fallback for other C
   compilers.

3. **Avoid lane-loop fallbacks where the operation is natively expressible.**
   `emit_vec.c` currently falls back to a lane loop for several binary
   operations even in `vector_size` mode (division/remainder/shifts are
   deliberately checked per lane because they trap, and masks/comparisons need
   byte-mask conversion).  For float vectors:
   - `f32`/`f64` add/sub/mul/div have no trap semantics in SafeC; emit native
     vector `+ - * /` in `vector_size` mode instead of a lane loop.
   - `fma` should lower to a native vector FMA when the target guarantees it
     (behind a target feature, per Q202), otherwise keep the documented
     portable lane order.
   - Comparisons currently produce the byte-lane `mask` by looping in the
     generated C even in `vector_size` mode; emit a native comparison vector
     plus a vectorized mask extraction where the architecture allows it (or
     keep the loop but make it a simple `for` loop GCC can unroll).

4. **Vector loads/stores and alignment.**  Keep checked vector `load`/`store`
   as one slice-range check per vector, not per lane, and emit direct
   `memcpy`/vector-pointer accesses with the documented alignment.  Provide a
   clear `unsafe`/unchecked counterpart already specified (`load_unchecked` /
   `store_unchecked`), but do not use it in `llm.sc`; the safe checked form
   should cost one compare per 8 floats.

5. **Reductions.**  Use the existing fixed balanced-tree `reduce_add` for
   deterministic SIMD reductions (the matmul inner accumulation order must
   stay compatible with the reference tolerance).  Document which reduction
   order each kernel needs (`reduce_add_ordered` for strict left-to-right).

6. **Tests and documentation.**  Extend `compiler/tests/` for SIMD float
   division, checked vector load/store traps, and vectorized LLM-kernel
   numerical equivalence at `-O2` under both `portable` and `vector_size`.
   Keep the strict-FP rule: no reassociation; the vectorizer must not change
   each lane's operation order.

**Expected win:** explicit `vec(f32, 8)` kernels give a predictable 4-8x on
element-wise/residual/GELU/softmax loops and let matmul accumulate 8 lanes per
iteration without relying on GCC's auto-vectorizer recovering structure from
the emitted C.

## Suggested implementation order

1. Emit structured loops/branches and drop redundant `usize` casts (item 3) —
   this makes every later analysis and GCC optimization easier and shrinks the
   generated C immediately.
2. Add the induction/base+extent bounds-check proof and checked/unchecked index
   distinction (item 2); measure `llm check` and `llm generate`.
3. Harden the SIMD float lowering and use `vec(f32, 8)` in `llm.sc` kernels
   (item 5); verify the debug-state check and deterministic generation still
   match the reference.

All three changes preserve the 100% safe surface: user code stays free of
`unsafe`, bounds traps remain defined, and the generated C keeps strict IEEE
754 semantics.

### Implemented in item 5 (`perf/simd-vec`)

- `--simd=vector_size` now lowers float vector `+`, `-`, `*`, `/` to native
  vector operators while keeping integer division/remainder and shifts in the
  checked per-lane form. Comparisons emit one native vector comparison and
  extract byte-lane `mask(N)` values with `__builtin_convertvector` (or a
  single-lane compare for `N = 1`).
- `fma(a, b, c)` uses a `target("fma")` helper only when the target feature
  list contains `fma`; otherwise it keeps the per-lane `(a * b) + c` order and
  `-ffp-contract=off` keeps it unfused. `reduce_add` uses the fixed balanced
  tree and `reduce_add_ordered` the left fold.
- Checked `load`/`store` perform one vector-range check (signed negative and
  `i + N <= len`, without overflow) and move the vector with `memcpy` in
  `vector_size` mode; portable mode performs the same one-per-vector check
  before its lane loop. `load_unchecked` / `store_unchecked` remain the unsafe
  counterparts.
- The `linux-x86_64` and `linux-aarch64` presets select `simd = vector_size`;
  `arm32-none`, the host fallback and `--simd=portable` keep the C99 struct
  fallback. Each use of the extension is still listed in the build report.
- `examples/llm/llm.sc` uses `vec(f32, 8)` with the checked load/store and
  vector arithmetic in encoder, layernorm, matmul (both tiled and naive),
  attention dot products/weighted sums, GELU, residuals and copy/add loops.
  Kernels keep scalar tails for lengths not divisible by eight.

Measured on this machine with the GPT-2 124M assets (`gcc -O2`, one run per
binary; generation output is byte-identical to the pre-SIMD baseline for both
16 and 64 tokens):

| Workload | baseline | `--simd=portable` | `--simd=vector_size` |
|---|---:|---:|---:|
| `llm check` (`B=4,T=64`, forward + debug compare) | 7.85 s | 4.72 s | 4.23 s |
| `llm generate ... 16 1337` | 1.12 s | 0.79 s | 0.91 s |
| `llm generate ... 64 1337` | 3.79 s | 2.44 s | 3.03 s |

Both SIMD builds compare logits with `max_diff = 0.001373` (well within the
1e-2 reference tolerance), pass the loss check, and select the same tokens as
the baseline.
