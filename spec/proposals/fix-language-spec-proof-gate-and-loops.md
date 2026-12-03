# Proposal: Align `--require=proved` Gate with Iterative Loops and Scope

Status: **Decided (Choice A + Choice B: default `--require=tested`, optional `decreases(e)` on `while` / C-`for` loops)**
Addresses: `spec/language.md` §8.5, §9.7, §9.9, §15.3; `spec/rules.md` C.4, C.6, G.4.5.

## Problem

1. **`while` / C-`for` loops fail the default build gate:**
   §9.7 states that `while` and C-style `for` loops fail structural termination and record `termination of f` as an assumption. §15.3 sets the default build gate to `--require=proved`, which rejects any obligation whose assumption set contains anything weaker than `proved`. Consequently, any contract or law unfolding a normal iterative C-style function fails a default build.
2. **Scope imbalance:**
   Committing to dependent types, termination checking, proof checking, and an independent `judge` verifier while leaving generic structs, struct lifetimes, `defer`, and `volatile` as **TBD** risks stalling the compiler before the base systems language is usable.

## Design Choices

### For the Default Gate (§15.3)
- **Choice A: Default to `--require=assumed` (or `--require=tested`) for normal builds; opt in to `--require=proved` for verified builds (Recommended)**
  - **Pros:** Everyday C-style iterative code compiles out of the box; proofs remain first-class and enforceable in CI/release builds via `--require=proved`.
  - **Cons:** Weakens the default verification posture; unproved assumptions can slip in unless `--require=proved` is passed.
- **Choice B: Keep `--require=proved` default, but add explicit termination measures (`decreases(e)`) for `while` loops**
  - **Pros:** Iterative functions can be proved terminating without rewriting them as structural recursion.
  - **Cons:** Adds loop-variant verification complexity to the verifier.

### For Feature Phasing
- **Choice A: Separate Core SafeC (memory-safe C99 systems language with generic structs, struct lifetimes, `defer`, `volatile`) from Verified SafeC (`prop`, `law`, `judge`) as distinct implementation phases (Recommended)**
  - **Pros:** Delivers a usable systems language early; proof system is built on a stable, complete type and borrow checker.
  - **Cons:** Delays formal verification features by one phase.
- **Choice B: Keep proofs in the initial phase as currently specified**
  - **Pros:** Validates proof integration early.
  - **Cons:** High risk of reworking the proof checker when generic structs and struct lifetimes are added later.

## Proposed Resolution

1. In §15.3, either change the default gate to `--require=tested` / `--require=assumed` (Choice A) or add a `decreases(e)` clause for `while` loops in §9.7 (Choice B).
2. Document the Core SafeC vs. Verified SafeC phase split in `research-docs/plan.md` and `spec/language.md` §0.1.