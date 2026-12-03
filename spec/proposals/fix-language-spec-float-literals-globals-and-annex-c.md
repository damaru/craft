# Proposal: Fix Default Float Literal, Global Declarations, and Annex C Drift

Status: **Decided (11a: Choice A, 11b: Choice A, 11c: Approved)**
Addresses: `spec/language.md` §5, §6.1, §6.4, §15.2 (E503), Annex C.

## Problem

1. **Default float literal is `f32` (§5):**
   `const x = 0.1;` silently infers `f32`, losing precision compared to C, Rust, Zig, and Python where unsuffixed float literals default to `f64` (or arbitrary-precision comptime floats). This conflicts with Design Rule 1 ("Correctness over simplicity").
2. **Unspecified top-level `var` and non-constant `const` (§6.4, §15.2):**
   E503 references `var globals`, and §6.4 defines top-level `const` only when the initializer is a compile-time constant. The spec never specifies whether top-level `var` is allowed, what initializers are legal for globals (C99 has no pre-`main` runtime constructors), or how global `var` interacts with ownership/borrowing.
3. **Annex C grammar drift:**
   - `let_stmt` requires `"=" expr`, contradicting §6.1's zero-initialized `var x: T;`.
   - `ctor_call` only lists `own | ptr | gc`, omitting `ref` and `mut`.

## Design Choices

### For Default Float Literal (§5)
- **Choice A: Default unsuffixed float literals to `f64` (Recommended)**
  - **Pros:** Matches C, Rust, and standard numerical expectations; avoids silent precision loss.
  - **Cons:** Reverses Q19; code wanting `f32` must annotate `const x: f32 = 0.1;`.
- **Choice B: Require explicit type context for all float literals (no default)**
  - **Pros:** Zero silent precision choice (matches Design Rule 2: explicit over implicit).
  - **Cons:** Slightly more verbose for quick expressions.

### For Top-Level Globals (§6.4)
- **Choice A: Allow top-level `var` and `const` only with compile-time constant initializers (or zero-init for `var`), and disallow `own(T)` in globals (Recommended)**
  - **Pros:** Lowers directly to C99 static-storage objects with zero runtime startup code; prevents global `own(T)` leaks.
  - **Cons:** No runtime-computed global initialization.

## Proposed Resolution

1. In §5 (and Q19), change the default untyped float literal type from `f32` to `f64` (Choice A).
2. In §6.4, explicitly specify top-level `var` and `const` rules (Choice A): initializers must be compile-time constants (or omitted for zero-initialized `var`), and `own(T)` is forbidden in static globals.
3. In Annex C, update `let_stmt` to allow optional `"=" expr` for `var` (`"var" ident ( ":" type [ "=" expr ] | "=" expr ) ";"`) and align `ctor_call` with §4.2.