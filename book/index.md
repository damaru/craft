# The SafeC Programming Language

A concise guide to SafeC for programmers who already know C, C++, Rust, or Go.

SafeC compiles to C99, enforces memory and thread safety statically without hidden runtime state, replaces the C preprocessor with typed compile-time execution, and integrates contracts and machine-checked proofs directly into the language. Every example in this book is also stored as a standalone source file under `book/examples/ch-xx/`.

## Table of Contents

- [Chapter 1. A Tutorial Introduction](ch01-introduction.md) — `main`, bindings, wrapping arithmetic, loops, slices, `str`, and how SafeC lowers to C99 (`book/examples/ch-01/`).
- [Chapter 2. Types, Operators, and Expressions](ch02-types-and-expressions.md) — primitive types, `Zeroable`, explicit `as` casts, operator precedence, bitwise safety, and tuples (`book/examples/ch-02/`).
- [Chapter 3. Control Flow and Pattern Matching](ch03-control-flow.md) — `if`, exhaustive `match`, ranges, guards, destructuring, loops, labels, and block-scoped `defer` (`book/examples/ch-03/`).
- [Chapter 4. Functions, Methods, and Modules](ch04-functions-and-modules.md) — signatures, `var` parameters, methods, Step-4 HM type inference, closures, `include`/`use`, and visibility (`book/examples/ch-04/`).
- [Chapter 5. Ownership, Borrowing, and Lifetimes](ch05-ownership-and-borrowing.md) — `own(T)`, `box`/`box_zeroed`/`unbox`, `Copy`/`Drop`, `&x`/`^x`, reborrowing, NLL liveness, named lifetimes, variance, and edge-inserted drops (`book/examples/ch-05/`).
- [Chapter 6. Structs, Enums, Unions, and Memory](ch06-structures-and-memory.md) — structs, tagged unions, C `union`, `str(a)`/`String`/`CStr`, `Arena`, `Rc`/`Arc`, `gc(T)`, and layout pragmas (`book/examples/ch-06/`).
- [Chapter 7. Error Handling](ch07-error-handling.md) — traps vs `Result(T, E)` (`T or E`), `?` and `ErrFrom`, `or` / `or else (e) { ... }`, `defer (e)`, `Error`/`ErrObj`, tuple returns, and `setjmp`/`longjmp` (`book/examples/ch-07/`).
- [Chapter 8. Generics, Requirements, and Trait Objects](ch08-generics-and-traits.md) — generic structs/enums/functions/methods, `requirement`/`satisfy`, operators, `Drop`, and sized fat-pointer trait objects `dyn_ref`/`dyn_mut`/`dyn_own` (`book/examples/ch-08/`).
- [Chapter 9. Compile-Time Execution and Metaprogramming](ch09-metaprogramming.md) — `const` evaluation, `when`, `comptime fn`, the `macro` head, `quote { ... }`, name and `unsafe` hygiene, and `pragma(comptime_type_args)` (`book/examples/ch-09/`).
- [Chapter 10. Laws, Contracts, and Proofs](ch10-laws-and-proofs.md) — `requires`/`ensures`/`old(x)`, static discharge `C.3a`, `theorem` (the `law` + proof-def pair; `law` is a deprecated alias), `by proof`/`test`/`assume`, induction, `prelude/laws.sc`, `--require`, and `judge` (`book/examples/ch-10/`).
  - [Chapter 10.1. A Programmer's Guide to Verified Software](ch10.1-laws-and-proofs.md) — step-by-step tutorial on contracts, `refl()`, `todo()`, case splits, induction + `rewrite`, `absurd`, lemmas, reports, and troubleshooting (`book/examples/ch-10.1/`).
- [Chapter 11. Structured Concurrency](ch11-concurrency.md) — `scope`, `timeout`, `start`/`spawn`, scoped borrows, `Send`/`Sync`, cancellation, `Mutex`, `RwLock`, `Atomic`, `Channel`, `select`, and actors (`book/examples/ch-11/`).
- [Chapter 12. Unsafe Code, C Interop, and Dynamic Files](ch12-unsafe-ffi-and-dynamic.md) — `unsafe`, `ptr(T)`, `volatile`, `var` globals, `extern "C"`, `cinclude`, `#line`, `Dyn`, `pragma(dynamic);`, and `<safec_dyn.h>` (`book/examples/ch-12/`).

## Reference Specifications

Normative details live in `spec/language.md`, `spec/grammar.md`, `spec/borrow-checker.md`, `spec/rules.md`, `spec/type-inference.md`, `spec/generics.md`, `spec/errors.md`, `spec/control-flow.md`, `spec/memory.md`, `spec/concurrency.md`, `spec/dyn.md`, and `spec/modules-and-tooling.md`.