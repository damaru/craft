# Proposal: Emit C99 `restrict` for Exclusive and Frozen Shared Borrows

Status: **Adopted and applied (Q201), 2026-12-07**
Amends: `spec/language.md` §13.3 (paragraph "Interior mutability and `const`", Q155: "never emits `restrict` for a borrow"); §4.2 lowering table; `spec/modules-and-tooling.md` §5 (configuration hash).
Why now: the choice changes what generated C *means*, so it cannot be added after programs and `unsafe` libraries depend on the current behaviour.

## Problem

The borrow checker (`spec/borrow-checker.md` §10.4) proves that a `mut(a, T)` is the only live path to its object for `a`. That is the exact property C99 `restrict` (6.7.3.1) asks for. Today the lowering throws it away: `mut(a, T)` becomes `T *` and `restrict` is dropped. The C optimiser must then assume any two pointers may alias.

This costs the numeric use cases (NumPy-, BLAS-, PyTorch-style kernels) the most. `saxpy(y: slice_mut, x: slice)` compiles to code that cannot be vectorised without a run-time overlap test, in a language that has already proved the overlap cannot happen. Rust (via LLVM `noalias`) and Fortran get this by construction.

## What `restrict` needs from the language

C99 `restrict` on pointer `P` says: if the object `P` points to is modified through any means, every access to it is through a pointer based on `P`, for the whole block (for a parameter, the function body).

| Source guarantee | `restrict` obligation |
|---|---|
| `mut(a, T)` parameter is exclusive for `a`, and `a` outlives the call | holds for the whole body |
| `ref(a, T)` parameter: no `mut` to the object while `a` lives | holds **only if** the object cannot change through the `ref` either, so `T` must have no interior mutability |
| reborrow `^*p`, field and element borrows inside the body | the new pointer is *based on* `P`, so it is allowed |
| `ptr(T)`, `own(T)`, `gc(T)` | no guarantee, no `restrict` |

Interior mutability (Q155: `Atomic`, `Cell`, `Mutex`, `Rc`, `Arc`, `gc` targets, ...) is the trap. Two `ref(Cell(i32))` to one cell are legal in SafeC, and a write through one while the other is `restrict` is undefined behaviour in C. So `ref` needs a predicate, "freeze": `T` and every type it contains is outside the Q155 closed list.

## Design choices

### Choice A: keep dropping `restrict` (status quo)
- **Pros:** no new soundness dependency of the C output on the checker; any checker bug stays a safety bug, not a miscompile.
- **Cons:** the proof the language does is wasted; numeric code needs `unsafe` `restrict` through foreign C. Rule 4 ("anything possible with C") is met, but the safe version is slower than the C version.

### Choice B: `restrict` on function parameters only, gated by freeze (recommended)
- `mut(a, T)` parameter: `T *restrict`.
- `ref(a, T)` parameter with `T` freeze: `const T *restrict`.
- `slice_mut(a, T)` / `slice(a, T)` parameters are `{ptr, len}` structs and `restrict` on a struct member has no effect in C99, so the prologue hoists the pointer: `T *restrict p0 = s.ptr;` and all element accesses in that function go through `p0`. Applies when `T` is freeze (for `slice`).
- Nothing on locals, fields, returns, closures' environments, or `own`/`gc`.
- **Pros:** sound by the checker's own guarantee; the parameter case is where nearly all of the benefit is; C99 only (rule 5).
- **Cons:** the C output is now only as correct as the checker plus `unsafe` code; see "Consequences".

### Choice C: `restrict` on locals and block-scope reborrows too
- **Pros:** more optimisation inside one function.
- **Cons:** `restrict` on block-scope pointers has subtle scope rules (6.7.3.1p4 to p5) and interacts with NLL regions, which end before the C block ends. Not recommended until B has a test corpus.

## Proposed resolution (Choice B)

1. Replace the sentence "never emits `restrict` for a borrow" in §13.3 by the table above.
2. Define the **freeze** predicate: a type is freeze when it is not on the Q155 list and none of its fields, payloads, or type arguments' stored values is. Computed at monomorphisation.
3. Generic code is unaffected: the decision is made per instantiation, because lowering happens after monomorphisation.
4. **`unsafe` contract.** Building a `mut`/`ref` from a `ptr` (`unsafe`) asserts the exclusivity above. Before this change, breaking it was a checker-level unsoundness; after it, it is also C undefined behaviour. State this in `spec/memory.md` §3.
5. **Opt-out.** A build option `--restrict=off` and an item pragma `pragma(no_restrict)` (reserved in the pragma list of Q111). The option is recorded in the configuration hash. Intended use: bisecting a suspected miscompile, and wrapping a hand-written `unsafe` routine whose contract is weaker.
6. **Test obligation.** The conformance suite compiles every example with and without `restrict` and requires identical output, and has a negative corpus of programs that alias through `unsafe` and are documented as undefined.

## Consequences and risks

- The checker becomes part of the trusted base for *optimisation correctness*. This is the same trade Rust made. It argues for gating on the checker milestone (M5) and keeping the opt-out.
- Two `mut` parameters that are views of one allocation but touch disjoint elements (strided tensor views, `split_at_mut`) stay legal: `restrict` is about the elements actually accessed, not the address ranges. See `spec/proposals/tensor-view-stress-test.md`.
- A function called with `ref` and `mut` to the same object is already E001; no new rule is needed.
- Debug builds: the sanitizers do not understand `restrict`. Default to `--restrict=on` in release and `off` in debug is a defensible policy; decide before the build driver is written.

## Open questions

- Does a closure environment (`mut(a, (A) -> R)`) get `restrict` on its environment pointer? Proposed no in this version.
- Does `own(T)` as a parameter (unique owner) qualify? Sound, but the benefit is small; deferred.
