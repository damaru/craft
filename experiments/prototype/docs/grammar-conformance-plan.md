# Prototype: grammar.md conformance plan

Status: in progress, 2026-12-05. Baseline: commit `0d10f7a` (all 26 suites green; `check-examples.sh` reports **0/5** spec examples parsed).

## Goal

The prototype parser (`src/lexer.c`, `src/parser.c`, `src/ast.h`) accepts the complete syntax of `spec/grammar.md` (normative, Q114) and rejects what it rejects, with the E1xx codes of `spec/language.md` §15.2. The KPI is the line `examples parsed by prototype: N/5` printed by `experiments/check-examples.sh` (part of `make test`); the target of this plan is **5/5**.

## Non-goals (this plan)

- Semantics of the new constructs (generics, requirements, closures, tuples, patterns, `or`/`?`, concurrency, dynamic files). They come after the parser, driven by the examples (phase 2 below).
- Keeping retired syntax. Where grammar.md removed a form, the parser follows grammar.md and old tests move to new forms or to `tests/legacy/`.

## Safety rule

Syntax the back end does not model must never reach `src/lower.c` or the VM. Every new construct is parsed into its own AST kind. `src/check.c` rejects any kind it does not model with one diagnostic, `E499 not supported by the prototype: <construct>` (prototype-only code in the E4xx tooling range), at the construct's line. `--dump` prints the AST without checking, so the KPI measures parsing only.

## Stages (serial; each ends with `make test` green and a commit)

| # | Stage | Content |
|---|---|---|
| G1 | Infrastructure | `--parse-only`; `E_UNSUPPORTED`-style rejection in check.c for new kinds; parser golden tests (`tests/grammar/`, `ok_*.sc` + `.dump` expected, `err_*.sc` + expected `E1xx` line); syntax errors carry E-codes (E114 default) |
| G2 | Lexer | grammar.md §1: reserved words; `char`, float, duration literals; `0x 0o 0b` and `_` separators; E100/E101; all assignment ops `&= |= ^= <<= >>= *= /= %=`; `? ...`; `@` only in `fn @` (E112); `$` only as splice (E103) |
| G3 | Expression precedence | grammar.md §2.8 levels: postfix > prefix > `as` > mul > add > shift > bit chains (E108) > cmp non-assoc (E106) > `&&` > `\|\|` > `or` (non-assoc); range index as postfix; `expr_nostruct` (E105). Goldens mirror §2.8 |
| G4 | Types | §2.5: prefix words, `&T ^T`, `[N]T`, `[]T`, tuples, fn types `(A) -> R`, `T or E`, `_`, type args (type / lifetime / const / `dyn_bound`), `const` pointee |
| G5 | Items | §2.1–2.4: `pub`, file and item `pragma`, imports (`include`, `cinclude`, `use x = ...`), `const`/`var` items, generic struct/enum/union/type alias, `fn` with generic/`where`/contracts, methods `fn T(..).m`, `extern "C" { }`, `pub extern "C" fn`, `fn @`, requirement/satisfy/law/discharge, `test "name" { }`, item-level `when` |
| G6 | Statements | §2.6–2.7: binders and tuple destructuring, assign ops, tail expressions, `defer`, labels and `goto`, `break`/`continue` labels, `asm`, `scope [timeout]`, `while`/`for in`/C `for`, `decreases` |
| G7 | Expressions | §2.8–2.10: tuples, closures with `use [...]`, neutral call arguments (Q109), struct literals, `?`, `or else (p) { }`, `if`/`match`/blocks as expressions, array literals `[N]T{...}`, `start`/`spawn`/`select`, `when`/`quote` special forms, `list[...]`/`map{...}` in dynamic files |
| G8 | Patterns | §2.7: wildcard, literals and ranges, bindings, variants with payloads, struct patterns with `..`, tuple patterns, or-patterns, guards, `default` |
| G9 | Test migration | Old tests that use retired forms are rewritten to grammar.md forms, or kept unchanged in `tests/legacy/` with a note |
| G10 | KPI | 5/5 examples parse; update `spec/todo.md` row 8 and `docs/prototype-results.md` |

G1 notes (done): the kind is `X_UNSUPPORTED` (s: construct name). The E499 gate is `ast_gate()` (src/ast.c), called by `main.c` before `ct_expand` (except for `--dump`/`--parse-only`), by `ct.c` after each `include` parse, and at the start of `check_program`, so the VM never executes it. `--parse-only` does not expand `include`. Syntax errors print `FILE:N: syntax error[E1xx]: MSG` (`diag_print`). Hidden test hook: `select { ... }` at statement start parses to `X_UNSUPPORTED "select"` (G7 replaces it). `#` already gives E110.

G2 notes (done): the lexer follows grammar.md §1 with E100–E103 and E112 at lex time. Token kinds: `TK_NUM` (int: `_`, `0x 0o 0b`, lowercase prefixes only), `TK_FLOAT` (`1.5`, `1e9`; a number right after a `.` token is a tuple index and takes no fraction, exponent or suffix, so `t.0.1`, `0..n` and `1..2` split as expected), `TK_CHAR`, `TK_DUR`. Block comments `/* */` are skipped. Int literals keep their source text in `E_NUM` (`lit_parse` in types.c is the one decoder: `_`, bases, `010` = ten, which the prototype already did, so `tests/arrays/*leading_zero*` are unchanged); lowering strips nothing else and emits decimal `ULL`. Float literals stay `E_NUM` (the prototype has `f32`/`f64`, so they are supported, not gated; `tests/review6/err_r10_float_literal.sc` is unchanged). Char and duration literals parse to `X_UNSUPPORTED` "char literal" / "duration literal". `&= |= ^= <<= >>=` lex; a statement using them parses to `X_UNSUPPORTED` "bitwise compound assignment" (G6 models them). `@` is rejected by the lexer (E112) unless the previous token is `fn`. `$` not followed by a name is E103 in the lexer; `$name` outside a `quote` is E103 in the parser. Reserved words stay `TK_ID`; `is_reserved(tok)` (lexer.c) feeds `expect_id`, type names and `primary`: a reserved word as a name is E113 (`switch`: E109). `let`/`impl`/`trait`/`case` followed by a name or literal and `do {` at the start of a statement or item are E113 with the SafeC form named. String escapes are validated at lex time (`\q` is E100; `\'` is now accepted); `\u{..}` is valid in char literals only.

## Phase 2 (later, separate plan)

Semantic support for the constructs the examples use, one at a time, each behind the E499 gate: tuples, `or`/`?`, enums with payloads and patterns, methods, generics (monomorphisation), closures, `defer`, `Dyn`.
