# SafeC Specification TODO

Date: 2026-12-04. Tracks language, runtime, and tooling areas not yet specified in `spec/language.md`, `spec/rules.md`, `spec/borrow-checker.md`, `spec/type-inference.md`, or `spec/dyn.md`.

| # | Area | Scope | Proposal | Status |
|---|---|---|---|---|
| 1 | Concurrency & execution | Structured concurrency (`scope`/`start`/`spawn`), `Send`/`Sync`, trap recovery | `spec/concurrency.md` | **Done** |
| 2 | Type system & generics | Generic structs/functions, struct lifetimes, type aliases/C `union`, operator requirements, `dyn_ref`/`dyn_own`, `unbox` | `spec/generics.md` | **Done** |
| 3 | Control flow & ergonomics | Block-scoped `defer`/`defer (e)`, OR/range/guard/destructuring patterns, labelled `break`/`continue` | `spec/control-flow.md` | **Done** |
| 4 | Memory & low-level systems | Borrow-checked `Arena`, `Rc`/`Arc`, layout pragmas/`volatile`/asm, `std/utf8` | `spec/memory.md` | **Done** |
| 5 | Modules, stdlib & tooling | File-based `use` aliasing, `libsafec` overview, `E0xx`–`E5xx` + `--json`, `#line` debugging | `spec/modules-and-tooling.md` | **Done** |
| 6 | Proof extensions | Parametric generic proofs with per-instantiation assumption sets; arithmetic kept out of `absurd` | `spec/rules.md` | **Done** |
| 7 | Error handling & returns | `Result(T, E)` + `or`/`?` sugar, `Error`/`ErrObj`, tuple returns, `unsafe`-only `setjmp`/`longjmp` | `spec/errors.md` | **Done** |