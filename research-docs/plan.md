# SafeC Implementation Plan

Status: draft 0.1. Written before any compiler code for the whole language.
Companion documents: `requirements.md` (what and why), `spec/language.md` (the language).

## 1. Scope

SafeC is a C-based language with:
- no preprocessor; compile-time metaprogramming in the language (REQ-1),
- ownership and borrow checking with C-like inference (REQ-2 to REQ-11),
- an explicit `unsafe` boundary (REQ-9).

The implementation targets one C-compatible ABI, so SafeC code can call and be
called by C code.

## 2. Principles

1. Spec first. No phase starts until its spec sections are written.
2. Each phase ends with tests that map to acceptance criteria in `requirements.md`.
3. Safe subset first, then extend. Unsafe comes last (REQ-9).
4. Diagnostics are part of the feature: each error names the entity, the conflicting
   uses, and the control-flow path (see Stage 5 of the checker).
5. C semantics are the default. A SafeC change must be stated in `spec/language.md`
   as a delta from the C baseline.

## 3. Phases

### Phase 0: Specification (current)
- [x] Requirements REQ-1 to REQ-11 with functional requirements and acceptance criteria.
- [x] Borrow-checker stage plan.
- [ ] `requirements.md` holds all requirements, acceptance criteria, and open questions.
- [ ] `spec/language.md` is a language specification: C baseline by section, SafeC deltas marked with requirement IDs.
- Exit: every open question is either decided or listed with an owner and a due phase.

### Phase 1: Lexer and parser
- Tokens from C11 (C 6.4) plus `@`, `own`, `borrow`, `unsafe`.
- Grammar: C11 declarations, statements, and expressions, plus SafeC forms
  (`own`, `borrow`, `borrow mut`, `unsafe { }`, `@name(args)` at compile time).
- No `#` directives. A `#` is a diagnostic that points to the SafeC form (AC-1.1).
- Exit: parse the C test suite subset without the preprocessor; reject `#include`, `#define`, `#if` with diagnostics.

### Phase 2: Compile-time evaluation
- Compiler-context functions (FR-1.5), `@include` (FR-1.4), `@if`, `@error`, `@file`, `@line`, `@pragma`.
- Source-order evaluation per translation unit (FR-1.7).
- Failure reporting at the call site (FR-1.6).
- Exit: each row of the preprocessor-replacement table in `requirements.md` has a working form and a test (AC-1.3).

### Phase 3: Type checker
- C types (C 6.2.5) and derived types; qualifiers.
- Ownership types: `own T*`, `borrow T*`, `borrow mut T*` (REQ-2, REQ-11).
- Generated code from Phase 2 is type-checked (FR-1.8).
- Exit: type errors reported; AC-1.5 passes.

### Phase 4: Borrow checker
Staged as in the checker work:
- Stage 1: `own`, `borrow`, `borrow mut`, `free` in one function, flow-sensitive liveness. **Done** (`src/borrowck.c`, 10 tests pass).
- Stage 2: function signatures, move semantics (REQ-7), lifetime inference with annotations only where inference fails (REQ-10).
- Stage 3: regions and data structures with internal borrows (lists, trees).
- Stage 4: `unsafe` escape hatch (REQ-9), only after the safe subset is solid.
- Stage 5: diagnostics across all stages (allocation, every conflicting borrow, control-flow path).
- Exit: AC-2.x through AC-11.x pass.

The Stage 1 checker is written in C and is a prototype. The production checker
moves into the SafeC compiler once the type checker exists (Phase 3). This is open decision D2.

### Phase 5: Code generation
- First backend: C code. SafeC is translated to strictly conforming C99 (requirements.md design rule 5) and compiled by a system C compiler. No runtime beyond crt; the optional helper library libsafec is C99 and linked explicitly.
  This gives native code without a new backend, and it keeps the C ABI.
- Owned drops are emitted at scope exit (REQ-8). Moves emit no code.
- Borrows compile to plain pointers, with no runtime cost (FR-2.7, AC-2.4).
- Exit: a set of sample programs compile, run, and match expected output.
- Later (optional): direct native backend. Open decision D3.

### Phase 6: Standard library and FFI
- Wrappers for libc with `@include` of the C headers.
- Allocation runtimes (REQ-12): explicit allocation wrappers and an arena runtime in libsafec (C99, linked when named); the GC arena bound to Boehm-Demers-Weiser libgc, linked explicitly, behind a fixed binding interface.
- FFI calls require `unsafe` (AC-9.1).
- Exit: a sample program uses stdio and malloc/free through the checked API.

### Phase 7: Hardening
- Fuzzing the parser and checker.
- Regression tests for every diagnostic code (E001 to E003 and later).
- Documentation of every diagnostic.

## 4. Milestones

| Milestone | Phases | Outcome |
|-----------|--------|---------|
| M1 | 0 | Specs complete; plan agreed |
| M2 | 1, 2 | Parse SafeC; compile-time evaluation works |
| M3 | 3, 4 stages 1-2 | Type-checked safe subset with function-level borrow checking |
| M4 | 4 stages 3-5 | Data structures and full diagnostics |
| M5 | 5 | Sample programs run through the C backend |
| M6 | 4 stage 4, 6 | unsafe, FFI, stdlib wrappers |

## 5. Risks

- **R1 Scope of C.** C11 is large. Mitigation: the spec covers the constructs SafeC changes in full and states the rest by reference to C11.
- **R2 Inference quality.** Lifetime inference that is too weak forces annotations (REQ-10 fails); too strong gives confusing errors. Mitigation: Stage 2 tests on the `list_get` pattern and on the ambiguous-return case (AC-10.2).
- **R3 Diagnostics.** Path reporting becomes slow or noisy on large functions. Mitigation: cap path length, show the first divergence.
- **R5 GC root finding.** A collector must find roots. Conservative stack scanning is platform-specific. Mitigation (decided): root finding is delegated to libgc, linked explicitly, so generated code stays C99 and needs no root maps. Residual risk: libgc's platform support and its interior-pointer behaviour must be tested on each target.
- **R4 Unsafe creep.** Escape hatches grow until the checker is bypassed. Mitigation: `unsafe` is marked in source and never inferred (FR-9.3); reviews count unsafe blocks.

## 6. Open decisions

| ID | Decision | Due |
|----|----------|-----|
| D1 | Q1 to Q9 in `requirements.md`. Decided: Q1, Q2, Q3, Q5, Q6, Q7, Q8, Q9. Open: Q4 (macro-like versus ordinary compile-time functions) | Q4 before Phase 2 |
| D2 | Language of the production compiler (C prototype is done; the choice of host language for the full compiler) | before Phase 3 |
| D3 | Backend: C transpile only, or direct native | before Phase 5 |
| D4 | Compiler-context language. Decided (Q3): SafeC, possibly a subset, run by the SafeC interpreter built into the compiler | decided |

## 7. Definition of done for the language v0.1

- Every requirement in `requirements.md` has at least one passing acceptance test.
- `spec/language.md` has no section marked TODO.
- Every open question is decided or explicitly deferred to v0.2.
