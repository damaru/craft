# Proposal: A Specified, Opt-In Path to Fast Floating-Point

Status: **Adopted and applied (Q203), 2026-12-07**
Affects: `spec/language.md` §4.1 (Q72), `spec/modules-and-tooling.md` §5 (floating-point flags, E409), `spec/lib/math.md`.
Why now: Q172 refuses `-ffast-math` and friends globally (E409). That is right for correctness. Without a sanctioned alternative, numeric users will either fight the driver or leave for C. The alternative must exist before libraries are written.

## Problem

Strict IEEE per operator forbids three things numeric code needs:

1. **Contraction** `a*b + c` to FMA.
2. **Reassociation**, which is what lets a reduction (`sum`, `dot`) vectorise.
3. Nothing else: finite-math-only, reciprocal approximations and similar are **not** wanted and stay refused.

What is already available: `fma(x, y, z)` exists in `std/math` (`lib/math.md`, one rounding, correctly rounded). Explicit `fma` calls therefore solve (1) with no new feature. Only (2) and the convenience of (1) remain.

## Design choices

### Choice A: define the order, so no relaxation is needed (recommended first step)
A reduction whose order is part of its specification is vectorisable under strict IEEE, because the compiler sees independent accumulators in the source and needs no licence to reorder.
- `std/math` and `std/simd` provide `sum`, `dot`, `norm2` with a **specified** order: `K` interleaved accumulators (default `K = 8`) combined by a fixed balanced tree.
- Result is bit-identical on every target, still vectorisable. No flags, no pragma, no new semantics.
- **Cons:** the result differs from a naive left fold, so it must be documented as the defined result. Users who want left-fold get `sum_ordered`.

### Choice B: file-level relaxation pragma
`pragma(fp(contract))` or `pragma(fp(reassoc))` as a **file pragma** (language Q111 placement).
- SafeC already emits **one C file per source file** (language §2.1). So the driver can compile that C file with `-ffp-contract=fast` or `-fassociative-math -fno-signed-zeros -fno-trapping-math` (GCC/Clang) and the strict flags everywhere else. No in-file attribute games; GCC's per-function `optimize` attribute is unreliable.
- Never offered: `finite-math-only`, `reciprocal-math`, `unsafe-math-optimizations` as a bundle, `-Ofast`. E409 keeps refusing them from user flags; the driver, not the user, owns the relaxed flag set.
- **Semantics.** A float result computed under `fp(reassoc)` is *any* value reachable by contraction or reassociation of the written expression. It is not a pure function of its arguments across builds, so:
  - such a function is **not** admissible in `requires`/`ensures` or a proof (rules.md C.5, B.4: E513);
  - it is not usable in compile-time code (floats are excluded there already, Q46);
  - the configuration hash records the relaxed flag set per unit.
- **Hazard to specify.** Generic instantiations are emitted `static` in every unit that uses them (Q71). An instantiation made inside a relaxed file would be relaxed there and strict in another unit. Rule: relaxation applies only to code **written** in the pragma'd file; instantiations of foreign generics into that file are lowered into a separate strict region (or, simplest, forbidden: E4xx, "generic instantiation from a strict unit in a relaxed unit"). Pick one before implementing.
- **Cons:** relaxed code cannot be inlined into strict callers (separate C files, no LTO guarantee).

### Choice C: per-function pragma
Same semantics, but needs the driver to split a unit's functions into two C files. More machinery than B for little gain.

### Choice D: do nothing
Users compile with `-ffast-math` and E409 stops them. Rejected: it pushes the problem into build scripts the checker cannot see.

## Proposed resolution

1. Adopt A in `std/math` and `std/simd` immediately (library change only).
2. Reserve the file pragma name `fp` and the values `contract`, `reassoc`, and specify B as above; implement after the driver exists.
3. Keep E409 and the `FP_CONTRACT OFF` default unchanged.
4. Add one sentence to §4.1: "a deterministic reduction order is part of a library function's specification".

## Open questions

- Should `fp(contract)` imply that the compiler may *also* fuse across statements? GCC `-ffp-contract=fast` does; ISO C `FP_CONTRACT ON` only within an expression. Proposed: within an expression only, using the pragma where the family honours it and the flag otherwise.
- `float16`/`bfloat16` accumulate in `f32`: a rule belongs next to the `f16` reservation in `spec/proposals/simd-vector-types.md`.
