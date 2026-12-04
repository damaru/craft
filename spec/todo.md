# SafeC Specification TODO

Date: 2026-12-04. Tracks language, runtime, and tooling areas not yet specified in `spec/language.md`, `spec/rules.md`, `spec/borrow-checker.md`, `spec/type-inference.md`, or `spec/dyn.md`.

| # | Area | Scope | Proposal | Status |
|---|---|---|---|---|
| 1 | Concurrency & execution | Structured concurrency (`scope`/`start`/`spawn`), `Send`/`Sync`, trap recovery | `spec/concurrency.md` | **Done** |
| 2 | Type system & generics | Struct lifetimes, generic structs/functions, trait objects, operator requirements, type aliases & C unions | `spec/proposals/area-generics-and-types.md` | Open |
| 3 | Control flow & ergonomics | `defer`/`errdefer`, error propagation (`?`), pattern matching extensions, labelled `break`/`continue` | `spec/proposals/area-control-flow-and-ergonomics.md` | Open |
| 4 | Memory & low-level systems | Arena/region API, reference counting, inline asm/`volatile`/layout/SIMD, UTF-8 strings | `spec/proposals/area-memory-and-low-level.md` | Open |
| 5 | Modules, stdlib & tooling | Module/package system & `use`, `libsafec`, full formal grammar, diagnostics & `--json`, `#line` debugging | `spec/proposals/area-modules-stdlib-and-tooling.md` | Open |
| 6 | Proof extensions | Generic proofs inside requirements, fact-combination / `absurd` contradiction rules | `spec/proposals/area-proof-extensions.md` | Open |
| 7 | Error handling & returns | `Result(T, E)` vs exceptions, error objects, multiple/tuple returns, `setjmp`/`longjmp` | `spec/proposals/area-error-handling-and-returns.md` | Open |