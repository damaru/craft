# Review of SafeC Language Specification (`spec/language.md`)

Date: 2026-12-03
Reviewed: `spec/language.md` (version 2026-12-02), cross-checked against `spec/borrow-checker.md`, `spec/rules.md`, `spec/requirements.md`, and `spec/examples/cat.sc`.

## Summary & Core Tension

SafeC aims to be a C successor that lowers to strictly conforming C99 with zero hidden runtime, replaces the preprocessor with typed AST metaprogramming, enforces Rust-style ownership/borrowing with explicit allocation, and embeds an in-language dependent-type theorem prover (`prop`, `law`, `comptime fn`, `judge`) with no external solver.

The primary strategic issue is **priority inversion**: `v0.x` commits to a dependent type checker, structural termination checker, proof checker, and independent `judge` verifier, while deferring foundational systems-language features (generic structs, lifetime parameters on structs, type aliases, `defer`, `volatile`, threads, borrowing patterns in `match`, and struct-by-value FFI). That leaves the base systems language unable to express a safe `Vec<T>`, `Result<own(T), E>`, or `struct Reader { buf: ref(a, u8) }` while carrying research-compiler verification complexity.

## Broken Items & Proposals

### 1. Soundness Holes & Internal Contradictions

1. **[FIXED] Closure environment allocation & lifetimes** (§9.5, §11.1, §11.5, Design Rule 5)
   Escaping closures can be stored and returned, yet environment storage is declared an "implementation detail" exempt from explicit allocation. This hides an unspecified heap allocation / deallocation model in a zero-hidden-runtime language.
   Proposal: `proposals/fix-language-spec-closures-allocation.md` (applied to `spec/language.md` §4.6, §9.5, §9.6, §11.5, Annex A Q11).

2. **[FIXED] `gc(T)` copyability vs. static `mut` aliasing** (§9.8, §11.4, §10.4)
   `gc(T)` is declared non-copyable, defeating shared/cyclic graphs; if made copyable, static `mut` exclusivity becomes unsound without runtime borrow checks.
   Proposal: `proposals/fix-language-spec-gc-aliasing-copy.md` (Choice A applied to `spec/language.md` §4.3b, §9.8, §11.4).

3. **[FIXED] `ptr(T)` marked non-copyable** (§9.8, §4.3b, §7.1, `cat.sc`)
   Marking `ptr(T)` non-copyable breaks `cat.sc` (which passes `name: ptr u8` to multiple functions) and breaks `argv[i]` via `Index` (which returns by copy).
   Proposal: `proposals/fix-language-spec-ptr-copyability.md` (applied to `spec/language.md` §4.2, §4.3b, §9.8).

4. **[FIXED] Missing deref/reborrow rules and `const` mutability ambiguity** (§4.2, §4.7, §4.8, §6.1, §7.2, `cat.sc`)
   `cat.sc` passes `^c` (where `c: own(Chunk)`) to `mut(Chunk)` and `&chunk` (where `chunk: mut(Chunk)`) to `ref(a, Chunk)`. Under §4.2 and §4.8, those have types `mut(_, own(Chunk))` and `ref(_, mut(Chunk))` with no coercion rule. `const c: own(Chunk)` is also mutated via `^c`, contradicting §4.7.
   Proposal: `proposals/fix-language-spec-borrow-coercion-and-const.md` (4a: Choice B, 4b: Choice A applied to `spec/language.md` §4.7, §7.2; `spec/borrow-checker.md` §10.4; `spec/examples/cat.sc`).

5. **[FIXED] Owned values trapped in enums, structs, and arrays** (§4.3b, Q36, Q42)
   No moves out of struct fields or `a[i]`/`*p`, and non-copyable enum payloads can only be matched with `_`. An `own(T)` placed in an enum can never be extracted or borrowed in safe code.
   Proposal: `proposals/fix-language-spec-owned-values-in-aggregates.md` (Choice A applied to `spec/language.md` §4.3b, §13.1, Annex A Q50).

### 2. Violations of Design Rule 5 (Strictly Conforming C99)

6. **[FIXED] C99 lowering conformance gaps** (§0.3, §4.1, §4.3, §4.7, §7.1, §11.4, §12.3)
   Wrapping signed arithmetic and signed `>>` rely on C99 UB or implementation-defined behavior; `[0]T` lowers to invalid C99; Boehm GC is non-conforming C99; MMIO in `unsafe` has no `volatile` mechanism.
   Proposal: `proposals/fix-language-spec-c99-lowering-conformance.md` (6a: Choice B, 6b: Choice A, 6c: Choice A, 6d applied to `spec/language.md` §0.3, §4.1, §4.3, §11.4, §12.3, §13.1).

7. **[FIXED] FFI struct-by-value ban and unrealistic `cinclude`** (§3.3, §13.3, Design Rule 4)
   Banning structs by value in foreign calls breaks Design Rule 4 for common C APIs. Requiring C headers included by `cinclude` to be valid SafeC excludes virtually all real C headers.
   Proposal: `proposals/fix-language-spec-ffi-structs-and-cinclude.md` (7a: Choice A, 7b: Choice A applied to `spec/language.md` §3.3, §13.3).

### 3. Pipeline & Metaprogramming Flaws

8. **[FIXED] Impossible linear compilation pipeline and buggy `foreach` example** (§2.2, §3.1, §3.4, §3.5)
   Evaluating unscoped/unparsed `comptime fn` calls (which have no `@` at call sites and take typed ASTs) before parsing (§2.2 steps 3-4) is logically impossible. The `foreach` example in §3.5 has hygiene and double-evaluation bugs.
   Proposal: `proposals/fix-language-spec-compilation-pipeline-and-macros.md` (8a: Choice A, 8b applied to `spec/language.md` §2.2, §3.4, §3.5).

### 4. Proofs, Control Flow, and Spec Drift

9. **[FIXED] Default `--require=proved` gate vs. `while` loops** (§8.5, §9.7, §9.9, §15.3)
   `while` and C-`for` loops fail structural termination and record an assumption, failing the default `--require=proved` build for normal iterative C-style code.
   Proposal: `proposals/fix-language-spec-proof-gate-and-loops.md` (Choice A + B applied: default `--require=tested` and optional `decreases(e)` on `while` / C-`for` loops in `spec/language.md` §8.5, §9.7, §9.9, §15.3, Annex A).

10. **[FIXED] Mandatory `default` on exhaustive `match`, `if` stmt/expr split, and `switch` contradiction** (§1.4, §4.3b, §7.7, §8.3, §8.4, Annex C)
    Requiring `default` on already-exhaustive `match` forces unreachable dead arms. `if` expression (`else` required) vs. `if` statement (`else` optional) is muddled. `switch` is called a non-keyword yet rejected as an error.
    Proposal: `proposals/fix-language-spec-match-default-and-if-syntax.md` (10a: Choice A, 10b, 10c: Choice A applied to `spec/language.md` §1.4, §4.3b, §7.7, §8.3, §8.4, Annex A).

11. **[FIXED] Default `f32` literals, unspecified globals, and Annex C drift** (§5, §6.4, §15.2, Annex C)
    Defaulting float literals to `f32` causes silent precision loss. Top-level `var` and non-constant `const` globals are unspecified despite E503 referencing `var globals`. Annex C disagrees with §6.1 (`let_stmt`) and §4.2 (`ctor_call`).
    Proposal: `proposals/fix-language-spec-float-literals-globals-and-annex-c.md` (11a: Choice A, 11b: Choice A, 11c applied to `spec/language.md` §5, §6.4, Annex A, Annex C).

## What Works Well

- Prefix/constructor pointer types (`own`, `ref`, `mut`, `ptr`, `gc`) and explicit borrow operators (`&x` vs `^x`) are clear and eliminate C's declarator spiral rule.
- No implicit numeric coercions, explicit bounds checking with opt-out, and zero-initialized locals (except `own`) remove major classes of C UB.
- Explicit error-code ranges and structured diagnostics (§15) are well-designed.