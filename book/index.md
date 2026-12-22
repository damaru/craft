# The Craft Programming Language

A concise guide to Craft for programmers who already know C, C++, Rust, or Go.

Craft compiles to C99, enforces memory and thread safety statically without hidden runtime state, replaces the C preprocessor with typed compile-time execution, and integrates contracts and machine-checked proofs directly into the language. Every complete example in this book is stored as a standalone source file under `book/examples/ch-xx/` and verified by `book/verify.sh`.

## Quick Reference (LLMs & Coding Agents)

- [Craft Quick Reference & Grammar](llm-guide.md) — single-page terse feature overview, critical differences from C/Rust/Go/C++, canonical idioms, and complete EBNF grammar.

## Table of Contents

- [Chapter 1. A Tutorial Introduction](ch01-introduction.md) — `main`, bindings, wrapping arithmetic, slices, `str`, and the 8-step C99 pipeline (`book/examples/ch-01/`).
- [Chapter 2. Types, Operators, and Expressions](ch02-types-and-expressions.md) — primitive types, literals, explicit `as` casts, `Zeroable`, operator precedence, bitwise safety, `sizeof`/`typeof`, and tuples (`book/examples/ch-02/`).
- [Chapter 3. Control Flow and Pattern Matching](ch03-control-flow.md) — `if`, exhaustive `match`, ranges, guards, `pragma(non_exhaustive)`, loops, labels, `diverges`, and block-scoped `defer` (`book/examples/ch-03/`).
- [Chapter 4. Functions, Methods, and Modules](ch04-functions-and-modules.md) — signatures, `var` parameters, methods, Hindley-Milner type inference, explicit closures, `include`/`use`, and visibility (`book/examples/ch-04/`).
- [Chapter 5. Ownership, Borrowing, and Lifetimes](ch05-ownership-and-borrowing.md) — `own(T)`, `box`/`box_zeroed`/`unbox`, `Copy`/`Drop`, `&x`/`^x`, disjoint borrows, reborrowing, NLL liveness, named lifetimes, variance, and edge-inserted drops (`book/examples/ch-05/`).
- [Chapter 6. Structs, Enums, Unions, and Memory](ch06-structures-and-memory.md) — structs, tagged unions, C `union`, `str(a)`/`String`/`CStr`/`std/utf8`, `Arena`, `Rc`/`Arc`, `gc(T)`, and layout pragmas (`book/examples/ch-06/`).
- [Chapter 7. Error Handling](ch07-error-handling.md) — traps vs `Result(T, E)` (`T or E`), `?` and `ErrFrom`, `or` / `or else (e) { ... }`, `defer (e)`, `Error`/`ErrObj`, tuple returns, and `setjmp`/`longjmp` (`book/examples/ch-07/`).
- [Chapter 8. Generics, Requirements, and Trait Objects](ch08-generics-and-traits.md) — generic structs/enums/functions/methods, `requirement`/`satisfy`, coherence, `std/derive`, operators, `Deref`, `Drop`, and sized fat-pointer trait objects `dyn_ref`/`dyn_mut`/`dyn_own` (`book/examples/ch-08/`).
- [Chapter 9. Compile-Time Execution and Metaprogramming](ch09-metaprogramming.md) — `const` evaluation, `when`, `macro`/`comptime fn`, `quote { ... }`, name and `unsafe` hygiene, `pragma(comptime_type_args)`, `std/meta`, and `std/derive` (`book/examples/ch-09/`).
- [Chapter 10. Laws, Contracts, and Proofs](ch10-laws-and-proofs.md) — `requires`/`ensures`/`old(x)`, static discharge `C.3a`, `theorem`, `by proof`/`test`/`assume`, induction, `std/induct`, `prelude/laws.craft`, `--require`, and `judge` (`book/examples/ch-10/`).
  - [Chapter 10.1. A Programmer's Guide to Verified Software](ch10.1-laws-and-proofs.md) — step-by-step tutorial on contracts, `refl()`, `todo()`, case splits, induction + `rewrite`, `absurd`, lemmas, reports, and troubleshooting (`book/examples/ch-10.1/`).
- [Chapter 11. Structured Concurrency](ch11-concurrency.md) — `scope`, `timeout`, `start`/`spawn`, scoped borrows, `Send`/`Sync`, cancellation, `Mutex`, `RwLock`, `Condvar`, `Atomic`, `Channel`, `select`, and actors (`book/examples/ch-11/`).
- [Chapter 12. Unsafe Code, C Interop, and Dynamic Files](ch12-unsafe-ffi-and-dynamic.md) — `unsafe`, `ptr(T)`, `volatile`, `var` globals, `extern "C"`, `cinclude`, `Dyn`, `pragma(dynamic);`, and `<craft_dyn.h>` (`book/examples/ch-12/`).

## Appendices

- [Appendix A. CLI, Building, and Tooling](appendix-a-cli-and-tooling.md) — `craft` commands, flags, target presets, runtime bindings, `#line` debugging, `--demangle`, lints, and `--json`.
- [Appendix B. Standard Library Tour](appendix-b-stdlib-tour.md) — prelude boundary, Tier 1 freestanding modules, Tier 2 allocating/OS modules, and compile-time libraries.
- [Appendix C. Compiler Error Reference](appendix-c-error-reference.md) — `E001`–`E617` diagnostic codes grouped by subsystem, with causes and fixes.

## Building and Verifying the Book

- Run `./book/verify.sh` from the repository root to verify that all examples match their chapter code blocks, pass retired-syntax checks, resolve all internal links, and parse with `craft`.
- If [mdBook](https://rust-lang.github.io/mdBook/) is installed, run `mdbook build book` (outputs HTML to `build/book/`) or `mdbook serve book`.

## Reference Specifications

Normative details live in `spec/language.md`, `spec/grammar.md`, `spec/borrow-checker.md`, `spec/rules.md`, `spec/type-inference.md`, `spec/generics.md`, `spec/errors.md`, `spec/control-flow.md`, `spec/memory.md`, `spec/concurrency.md`, `spec/dyn.md`, `spec/stdlib.md`, and `spec/modules-and-tooling.md`.
