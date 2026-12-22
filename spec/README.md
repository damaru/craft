# Craft Specification

This directory is the normative specification of Craft, current as of 2026-12-21. It is a decided snapshot: it contains no historical appendices, no decision log, and no open items. History is in git.

## Normative map

| Document | Scope |
|---|---|
| [language.md](language.md) | Core language: lexical structure, program model, compile-time evaluation, types, declarations, expressions, statements, functions, memory, unsafe code, foreign functions, behaviour, diagnostics. |
| [grammar.md](grammar.md) | Complete lexical and syntactic grammar. Normative for syntax only. |
| [borrow-checker.md](borrow-checker.md) | Ownership, moves, drops, borrows, lifetimes, control-flow joins, regions, concurrency, and the checking algorithm (`§10`). |
| [rules.md](rules.md) | Rules, laws, contracts, satisfactions, proofs, the checker, dispatch and coherence. |
| [type-inference.md](type-inference.md) | Inference, obligations, unification, monomorphisation and inference diagnostics. |
| [generics.md](generics.md) | Generic parameters, lifetime parameters on types, aliases, unions, operator requirements and trait objects. |
| [control-flow.md](control-flow.md) | `defer`, extended patterns and labelled loops. |
| [errors.md](errors.md) | Error values, `or`/`?`, error objects, multiple returns, `setjmp`/`longjmp`. |
| [memory.md](memory.md) | Arenas, reference counting, containers, interior mutability, layout and UTF-8. |
| [concurrency.md](concurrency.md) | Structured concurrency, `Send`/`Sync`, cancellation, synchronisation primitives and `select`. |
| [dyn.md](dyn.md) | The `Dyn` type, dynamic files and the C host API. |
| [modules-and-tooling.md](modules-and-tooling.md) | File-based modules, `libcraft` overview, diagnostics, `--json`, `#line` and building/linking. |
| [bindings.md](bindings.md) | C contracts of the libcraft bindings: thread, OS, GC, math and platform hooks. |
| [requirements.md](requirements.md) | Design rules, requirements, functional requirements and acceptance criteria. |
| [stdlib.md](stdlib.md) | Standard library catalogue: tiers, modules and exclusions. |
| [lib/README.md](lib/README.md) | Conventions for the per-module standard library specifications in `lib/`. |

## Reading order

1. `language.md` — the core language and its model.
2. `grammar.md` — syntax, alongside `language.md` §1 and the expression/statement chapters.
3. `borrow-checker.md`, `type-inference.md`, `generics.md` — the static analysis and generic model.
4. `rules.md` — laws, contracts and proofs.
5. `errors.md`, `control-flow.md`, `memory.md`, `concurrency.md`, `dyn.md` — language areas built on the core.
6. `modules-and-tooling.md`, `bindings.md`, `stdlib.md`, `lib/*.md` — modules, the standard library and the C-side contracts.
7. `requirements.md` — design rules and acceptance requirements.

## Normative rules

- `language.md` is the hub. Where a companion specifies an area, that companion is normative for that area; where a companion and `language.md` disagree, the more specific rule governs and the disagreement is a defect.
- `grammar.md` is normative for syntax only. A semantic rule may reject a form the grammar accepts; the semantic rule applies.
- `stdlib.md` is the index of the standard library. Each `lib/<module>.md` is normative for its module; where a module file restates an anchored API, the anchoring language section stays normative.
- `bindings.md` governs C names, status codes, ABI markers and capability macros when a library file differs.

## Checking

Run the structural checks with:

```sh
sh spec/check.sh
```

The checker verifies that relative links and specification-file references resolve, that no file repeats a heading, and that historical markers do not reappear.
