# SafeC Specification TODO

Date: 2026-12-04. Tracks the areas that were specified in companion documents. Under language.md Q115 the companion specs are normative and `spec/language.md` summarises each area with a pointer; the last column records that summary.

| # | Area | Scope | Proposal | Status | In language.md |
|---|---|---|---|---|---|
| 1 | Concurrency & execution | Structured concurrency (`scope`/`start`/`spawn`), `Send`/`Sync`, trap recovery | `spec/concurrency.md` | **Done** | Merged (Q115): §14.2, §10.11, Annex A T |
| 2 | Type system & generics | Generic structs/functions, struct lifetimes, type aliases/C `union`, operator requirements, `dyn_ref`/`dyn_mut`/`dyn_own`, `unbox` | `spec/generics.md` | **Done** | Merged (Q115): §6.5, §6.7, §9.8, Annex A GEN |
| 3 | Control flow & ergonomics | Block-scoped `defer`/`defer (e)`, OR/range/guard/destructuring patterns, labelled `break`/`continue` | `spec/control-flow.md` | **Done** | Merged (Q115): §4.3b, §8.4, §8.5, §8.8, Annex A CF |
| 4 | Memory & low-level systems | Borrow-checked `Arena`, `Rc`/`Arc`, layout pragmas/`volatile`/asm, `std/utf8` | `spec/memory.md` | **Done** | Merged (Q115): §4.5, §4.7, §11.1, §11.3, Annex A MEM |
| 5 | Modules, stdlib & tooling | File-based `use` aliasing, `libsafec` overview, code ranges of language.md §15.2 (Q116) + `--json`, `#line` debugging | `spec/modules-and-tooling.md` | **Done** | Merged (Q115): §13.1, §15.1, Annex A MOD |
| 6 | Proof extensions | Parametric generic proofs with per-instantiation assumption sets; arithmetic kept out of `absurd` | `spec/rules.md` | **Done** | Merged (Q115): §9.9, Annex A Q95–Q97 |
| 7 | Error handling & returns | `Result(T, E)` + `or`/`?` sugar, `Error`/`ErrObj`, tuple returns, `unsafe`-only `setjmp`/`longjmp` | `spec/errors.md` | **Done** | Merged (Q115): §13.4, Annex A ERR |
## Open work

| # | Area | Status |
|---|---|---|
| 8 | Example checking | `experiments/check-examples.sh` lints `spec/examples/*.sc` for retired syntax and parses them with the prototype (`make test` in `experiments/prototype`). Since prototype stage G7 (2026-12-05) the prototype parser follows `spec/grammar.md` and **all five examples parse**; constructs the back end does not model are rejected by `--check` with E499. Open: type checking and running the examples needs semantic support (phase 2 of `experiments/prototype/docs/grammar-conformance-plan.md`). |
