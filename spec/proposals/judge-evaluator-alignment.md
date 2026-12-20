# Proposal: Pin Compiler, `judge`, and C99 Semantic Alignment for Core Evaluation

Status: **Adopted and implemented (M7, 2026-12-20)**
Target phase: **M7 (`proofs` & `judge` — Tier 4, order #13)** — pin `(target ...)` and `(eval ...)` headers in `.core` from day 1 of M7 so the compiler normalizer, `judge`, and C99 lowering stay aligned.
Amends: `spec/rules.md` §C.3, §D.3, §G.5; `spec/modules-and-tooling.md` §5.

---

## 1. Problem

SafeC's verification architecture relies on **three separate semantic evaluators** agreeing 100%:
1. The compiler's compile-time normalizer (`rules.md` §C.3),
2. The independent `safec --judge` evaluator (`rules.md` §D.3, written in <2,000 LOC of zero-shared-source C99), and
3. The emitted C99 code compiled by GCC/Clang/MSVC.

Two concrete TCB and maintenance risks emerge from this split:
1. **Target- and fuel-dependent definitional equality:** C.3 normalizes terms using target widths (`usize`/`isize`/`c_*`), wrapping arithmetic, and a fuel limit (`SI-018`). If `judge` uses a different fuel budget, misses a target width, or diverges on a subtle edge case (e.g., shift count normalization, negative-to-unsigned wrap, or `pragma(comptime_type_args)` evaluation), the compiler and `judge` can disagree—or worse, a proof accepted by `judge` can diverge from C99 runtime behavior.
2. **`pragma(comptime_type_args)` breaks the minimal-TCB `judge` invariant:** `rules.md` §G.5 allows opting a type constructor into arbitrary `comptime fn` arguments. Running arbitrary `comptime fn`s (with reflection, loops, string ops, etc.) inside `judge` would explode `judge`'s size well beyond 2,000 LOC; *not* running them in `judge` means `judge` cannot independently check dependent types that use `pragma(comptime_type_args)`.

---

## 2. Design

### 2.1 Pin Target Parameters and Fuel Explicitly in the Core File Header
Require every emitted `.core` file consumed by `safec --judge` to carry a normative `(target ...)` and `(eval ...)` header:
```lisp
(core-version 1)
(target (ptr-bits 64) (c-int-bits 32) (c-long-bits 64) (endian little))
(eval (fuel 1000000) (max-depth 256))
(prelude-laws-sha256 "...")
```
- `safec --judge` reads target widths and fuel limits **directly from the core header** (and verifies they match the `.sci` configuration hash when invoked via `safec build --judge`).
- Fuel is added to the `.sci` configuration hash (`SI-018` resolved) whenever a unit contains proofs or dependent types, ensuring deterministic reproducibility across toolchains.

### 2.2 Forbid Arbitrary `comptime fn` Inside `judge`-Verified Core
Clarify the boundary of `pragma(comptime_type_args)` (`rules.md` §G.5):
- `comptime fn` arguments to a `pragma(comptime_type_args)` type constructor are **fully evaluated to closed ground values** during compilation *before* core emission.
- If a `comptime fn` call in a type argument is **closed** (all inputs are constants), the core file records only the resulting constant value (e.g., `16`), so `judge` never executes `comptime fn`s!
- If a `comptime fn` call in a type argument depends on an **abstract/open** variable (cannot be reduced before core emission), it is **rejected** in units verified under `--require=proved` (or restricted strictly to the C.5 pure subset that `judge` already evaluates). This preserves `judge`'s <2,000 LOC TCB unconditionally.

### 2.3 Shared Differential Conformance Harness (Zero Shared Source, Shared Test Oracle)
Mandate a normative **three-way differential test suite** in `compiler/tests/judge-diff/`:
- Every core primitive operation (wrapping `i8..i64`/`u8..u64`/`isize`/`usize` arithmetic, shifts, division/rem, comparisons, `match`, recursion, struct/enum projection) is tested across:
  1. Compiler C.3 normalizer,
  2. `safec --judge` evaluator, and
  3. Compiled & executed C99 binary.
- All three must produce bit-identical results (or identical trap/error behavior). This catches semantic drift between the three evaluators in CI without sharing a single line of implementation code.

---

## 3. Proposed Specification Changes

1. **`spec/rules.md` §D.3:** Add the `(target ...)` and `(eval ...)` header records to the normative core format; state that `judge` never evaluates `comptime fn` bodies outside the C.5 pure subset.
2. **`spec/rules.md` §G.5:** Clarify that `pragma(comptime_type_args)` permits closed `comptime fn` calls (reduced before core emission) and C.5-pure functions on open variables, while rejecting non-C.5 `comptime fn` calls on open variables (**E503**).
3. **`spec/modules-and-tooling.md` §5 (resolves SI-018):** Record default fuel (`1,000,000` steps) and frame depth (`256`) normatively, and include `--fuel` in the `.sci` configuration hash.

---

## 4. Compatibility, Migration & Open Questions

- **Compatibility:** Eliminates a silent TCB crack around `pragma(comptime_type_args)` and closes `SI-018` cleanly.
- **Open Question:** Should `safec --judge` also accept a `--dump-c99-axioms` audit mode that lists every C99 lowering assumption (e.g., `sizeof(usize) == ptr-bits / 8`, two's complement wrapping emulation)? Recommendation: yes—it reinforces SafeC's "nothing hidden" audit philosophy.
