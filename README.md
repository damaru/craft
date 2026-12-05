# SafeC

SafeC is a language based on C. It keeps C's syntax model and its compile-to-C99
workflow, and it changes the parts of C that are unsafe, implicit or inconsistent.
The first version has no preprocessor: metaprogramming is done by compile-time
functions written in SafeC.

## Layout

| Path | What it is |
|---|---|
| `spec/` | The specification. This is the main artefact. |
| `spec/language.md` | The language specification (types, declarations, expressions, functions, ownership, unsafe, diagnostics, Annex A decision log, Annex B deferred items). |
| `spec/grammar.md` | The complete SafeC grammar (lexical and syntactic, EBNF). |
| `spec/rules.md` | Laws, contracts, proofs, the checker and `judge` (the second checker), and the design decisions behind them. |
| `spec/borrow-checker.md` | The borrow checker rules. |
| `spec/requirements.md` | Requirements (REQ-n, FR-n.m, AC-n.m), design rules and the open questions. |
| `spec/proofs.md` | Redirect only. Laws, contracts and proofs are specified in `rules.md`. |
| `spec/examples/` | Example SafeC programs used by the spec (`cat.sc`, `print.sc`, `map.sc`, ...). |
| `research-docs/` | Background and reference material: notes on other languages (Zig, Rust, Bend, Marvin), the metaprogramming survey, candidate features, the implementation plan and the decision log. Not normative. |
| `experiments/prototype/` | The C prototype used to test the early design: parser, checker, obligation engine and interpreter, with its tests and reviews. Not a compiler for SafeC. |
| `experiments/spike/` | The early `cat` spike: a hand-written C lowering of a SafeC example and a Python helper. |
| `experiments/borrowck/` | The stage-one borrow checker prototype and its tests. |

## Status

The language specification is in draft (version 0.5 draft). The companion
documents in `spec/` are normative for their areas (Q115). The only open items
are listed in `spec/language.md` Annex B; the body marks them **TBD**.
The compiler is not written yet. The prototype in `experiments/` shows what
the early design can check, and it predates several decisions in the spec, so
the spec takes precedence where they differ.

## Building the experiments

    make -C experiments/borrowck test
    make -C experiments/prototype
    sh experiments/check-examples.sh

`check-examples.sh` lints `spec/examples/*.sc` for syntax the spec has retired
(it fails the run if any is found) and reports, for information only, whether the
prototype parser accepts each example. The prototype predates `spec/grammar.md`,
so most examples are not accepted by it; a full parse and type check of the
examples needs a grammar.md-conformant parser (see `spec/todo.md`).

## Conventions

- Normative text lives in `spec/`. Anything elsewhere is background.
- Decisions are recorded in `spec/language.md` Annex A. Rule-level decisions are
  in `spec/rules.md`.
- The spec refers to research documents by file name, which are in `research-docs/`.
