# PRD: Craft compiler M0, the rest of the scaffold: conformance runner, CI, docs, base containers, diagnostic notes/fixes/lints, and the `safec` driver

Status: draft
Workspace: existing (`compiler/`, commit 96188d7 holds `src/base/{base,arena,intern,srcmap,diag}` and `tests/unit/`)
Parent: docs/plans/safec-compiler.md (milestone M0)
Depends on: docs/plans/compiler-base.md (done, merged as 96188d7)
Related: spec/modules-and-tooling.md §3 (diagnostic form, `--json`, lints), §5 (build, interfaces, hashes); spec/language.md §14.4 (traps), §15.1–§15.2 (diagnostics, codes), Q116, Q153, Q160, Q172; spec/borrow-checker.md §10.7 (`implicit_drop`); spec/concurrency.md (`unused_scope_result`, line 54); spec/lib/process.md (`unwaited_child`, L-process-1); `experiments/prototype/tests/*/run.sh`, `experiments/prototype/Makefile` (conventions kept)

## Problem

`compiler/` has a base layer and four unit tests, nothing else. The parent plan's M0 row also promises "`compiler/` layout, Makefile, `base/`, diagnostics with codes and `--json`, test driver, CI script", with the pass condition "`make test` runs an empty suite on Linux". Measured against that, and against what M1 to M10 will need on day one, these parts are missing:

- **No conformance driver.** Parent Requirement 4 and the Testing strategy define `ok_*`, `err_*`, `trap_*` tests with `// run:` and `// expect: Ennn line N`, one directory per spec area, a Q-row index `tests/qrows.txt` and `make qcheck`. None of it exists. Every later milestone would otherwise invent its own `run.sh`, as the prototype did (24 near-identical scripts under `experiments/prototype/tests/*/run.sh`, each with its own error format).
- **No CI script.** Requirement 1 says the compiler builds with GCC and Clang. Only `cc` (GCC here) has been run; Clang was checked once by hand on 2026-12-07 and passes. Nothing enforces it, nor a clean build, nor sanitizer runs.
- **No `compiler/docs/`.** The parent plan names `architecture.md`, `sir.md`, `interface-format.md`, `core-format.md` and `spec-issues.md`. The spec-feedback loop (parent, "Spec feedback loop") has nowhere to write.
- **Diagnostics are not complete.** `diag.h` has no notes and no suggested fix, although spec/language.md §15.1 says a diagnostic gives a fix "where possible" and the JSON form carries `"notes": [...]` and `"fix"` (modules-and-tooling.md §3; `diag.c` hard-codes `"notes":[],"fix":null`). Lints are "named warnings without codes", each with a level `allow`/`note`/`warn`/`deny` set by `--lint NAME=LEVEL` (§3); `diag_add` requires a numeric code, so a lint cannot be reported.
- **No `safec` binary.** There is no CLI to run, so `--json` and the Q153 columns cannot be exercised end to end, and M1 would have to create the driver and the conformance flags in the same milestone as the parser.
- **Base lacks the containers the next milestones use.** The parent layout lists `vec.h`, `map.c`, `hash.c`, `json.c` in `src/base/`. `intern.c`, `srcmap.c` and `diag.c` each grow their own arrays with `xrealloc`. M1 (token and node lists) and M2 (scopes, module tables) would each write their own.

## Goal

At the end of M0:
- `make -C compiler test` builds everything, runs every unit test, the conformance runner's self-test and the `safec` CLI test, and is green with GCC and Clang. `sh compiler/ci.sh` does this for both compilers in a sanitized debug and an optimised configuration.
- `compiler/tests/run.sh` is the single driver for all conformance tests of M1 to M10. A milestone adds a directory under `compiler/tests/` with `ok_*.sc`/`err_*.sc`/`trap_*.sc` files and a one-word `mode` file, and nothing else.
- `compiler/docs/` exists with `architecture.md`, `testing.md`, `spec-issues.md` and the three format placeholders.
- `Diags` supports notes, a suggested fix and codeless lints with levels, and prints them in human form and in the NDJSON form of modules-and-tooling.md §3.
- `build/safec` exists: `safec --version`, `--help`, `--json`, `--lint NAME=LEVEL`, `--list-lints`, input files loaded into a source map, a stage table that M1 and later milestones extend, and exit codes.
- `base/` has `vec.h`, `map.c`, `hash.c` (64-bit hash and SHA-256), `json.c` (writer).

## Non-goals

- No lexer, parser or any `--parse-only`/`--check`/`--dump-*` behaviour: those flags are added by M1 and M2. The `compile`/`build`/`link`/`test` subcommands are recognised but only `compile` reaches the (empty) stage table; the others exit 2 with "not implemented".
- No generated-C handling in the runner beyond the contract: the `compile` and `run` modes are specified here but exercised only by the runner's self-test with a stub `safec`. Their real command lines are finished by M6 in one file (`tests/lib/mode.sh`).
- No JSON reader (see Decision D1), no `Set`, no arena-backed vector. Add on first real need.
- No macOS, Windows or CI-provider integration (a GitHub Actions file would only call `ci.sh`; see Open questions).
- No change to the behaviour of existing `arena`, `intern`, `srcmap` modules, and no refactor of `intern.c` onto the new `map`/`hash`.
- No new language semantics. Where the spec is silent the choice is recorded in `compiler/docs/spec-issues.md` (see Open questions).

## Requirements

Numbered, each checkable with one command. The headings say which stage delivers each group: M0a (build, runner, CI, docs), M0b (base), M0c (driver).

### Build, test targets, CI (M0a)

1. (parent Req 1) `make -C compiler` builds `build/libbase.a` from `src/base/*.c` and `build/libcomp.a` from every other `src/*/*.c` except `src/driver/main.c`, under `-std=c11 -Wall -Wextra -Wpedantic -Werror`, with GCC and with Clang. `CC`, `B` (build dir, default `build`), `OPT` (default `-O0`) and `SAN` (default `-fsanitize=address,undefined -fno-sanitize-recover=all`) can be overridden on the command line. An empty `libcomp.a` is not an error. Objects are compiled to `$(B)/obj/<dir>/<name>.o` and archived under directory-prefixed member names `<dir>__<name>.o`, so a `.c` basename may repeat across `src/` directories (`ar` stores members by basename and would otherwise replace one with the other).
2. Header dependencies are tracked with `-MMD -MP`: after `touch src/base/diag.h`, `make -C compiler -n` lists the objects that include it, and nothing else. Later milestones add `.c` files and directories without editing the Makefile. The Makefile ends with `-include mk/*.mk`; a later milestone that needs an extra rule (another archive, a tool, a test target) adds its own fragment `mk/<area>.mk` and appends to the variables `TEST_TARGETS` and `ALL_TARGETS` there. **Only M0 edits `compiler/Makefile`.**
3. `make -C compiler test` runs `test-unit` (every `tests/unit/test_*.c`), `test-conf` (`sh tests/run.sh --selftest`, then `sh tests/run.sh`), from M0c `test-cli`, and every target in `TEST_TARGETS`. It returns non-zero if any of them fails. `make -C compiler test-unit`, `test-conf`, `qcheck`, `qindex` exist as separate targets. A unit test `tests/unit/test_X.c` is built as `$(B)/unit/test_X` and linked with `libcomp.a libbase.a`; `make -C compiler test-unit ONLY=test_X` builds and runs that one test (the form every later "done when" uses). Make targets that run scripts export `SAFEC_REPO` (the repository root, `$(abspath ..)`), so scripts that read `spec/` or `book/` never guess the path. The full contract is "Build layout contract" under Interfaces. (Parent M0 pass condition: an empty suite runs on Linux.)
4. `sh compiler/ci.sh` (POSIX sh) builds from clean in a private build dir per configuration and runs `make test` for each pair of {`gcc`, `clang`} × {sanitized debug (`OPT=-O0`, default `SAN`), optimised (`OPT=-O2 SAN=`)}. One of the four builds uses `make -j4` to catch missing dependencies between rules. A missing compiler is a failure unless `--only gcc` or `--only clang` is given. `ASAN_OPTIONS=detect_leaks=1` and `UBSAN_OPTIONS=halt_on_error=1` are exported. It also fails if any file under `src/` or `tests/` mentions `docs/plans` (project rule: code never references plan files). It exits non-zero on the first failing configuration and prints one `ok`/`FAIL` line per configuration.

### Conformance runner (M0a)

5. (parent Req 4) `sh tests/run.sh [-v] [-j N] [--root DIR] [--update] [--selftest] [AREA[/TEST]...]` runs conformance tests. An **area** is a direct subdirectory of the root (default `tests`) that contains at least one `ok_*`, `err_*` or `trap_*` entry; `unit`, `lib`, `runner` and `cli` are never areas. A test is a file `ok_NAME.sc`, `err_NAME.sc`, `trap_NAME.sc`, or a directory `ok_NAME/`, `err_NAME/`, `trap_NAME/` whose entry point is `main.sc` (multi-unit tests; the directory is passed as `-I`).
6. It prints one line per test, sorted by name: `PASS area/name`, `FAIL area/name: reason`, `SKIP area/name: reason`, `XFAIL area/name: reason` or `XPASS area/name` (an XPASS counts as failed), then always the four-field line `conformance: P passed, F failed, S skipped, X xfail`, and exits 0 iff F = 0. With no areas it prints `conformance: 0 passed, 0 failed, 0 skipped, 0 xfail` and exits 0 without needing a `safec` binary. Output with `-j 4` is byte-identical to `-j 1`.
7. The runner reads directives from the leading `//` comment block of the test's entry file (`docs/testing.md` is the normative list, and the only one: later milestones add no runner directive): `expect`, `warn`, `run`, `args`, `stdin`, `exit`, `trap`, `timeout`, `flags`, `mode`, `dump`, `skip`, `xfail`, `requires`, `files`, `bindings`, `q`. Unknown keys (for example M1's informational `// grammar: 2.8`) are ignored by the runner, and `make qcheck` warns about a key that is neither a runner directive nor declared by a mode (so a typo such as `// opts:` for `// flags:` is caught). A mode may read **mode-specific keys** from the same header (`mode.sh` receives the parsed header): they are declared in `docs/testing.md` by the task that adds the mode (M7's `proof` mode reads `// proof:` and `// report:`). Semantics of each runner directive are checked by a fixture in `tests/runner/cases/` (Requirement 9). Later milestones add test areas (a `mode` file plus tests) and, through one designated task each, new modes and their keys in `tests/lib/mode.sh` and `docs/testing.md` (M1: `parse`; M2: `check`, `script`; M6: `compile`, `run`; M7: `proof`, `judge`; M10: `testmode`); `run.sh`, `one.sh`, `check.sh`, `hdr.awk` and `diags.awk` are not edited after M0.
8. Diagnostics are read only from the NDJSON that `safec --json` writes (modules-and-tooling.md §3). A test is matched on (severity, code or `lint:NAME`, file, line[, col]), with the Q153 column unit. The runner never parses human-form diagnostics. A mismatch in count, code, line or column is a `FAIL` that prints expected and actual.
9. `sh tests/run.sh --selftest` runs the runner over `tests/runner/cases/` with the stub `tests/runner/fake_safec`, and compares the result lines to each area's `expected.txt`. The fixtures include negative cases that must come out as `FAIL` (wrong line, missing diagnostic, extra error, wrong stdout, trap kind mismatch, golden mismatch) as well as positive ones, for every directive of Requirement 7.
10. `--update` rewrites the golden files of `// dump:` tests from the actual output. A `// skip: REASON` test is counted as skipped and never run.
11. (parent Testing strategy) `make qcheck` (`tests/qcheck.sh`) prints how many Annex A rows of `spec/language.md` have a test whose `// q:` header names them, how many are waived `n/a`, and the rows with no test, with the milestone they are due in. The row universe is read from the spec: 203 rows today, the 200 rows `Q<n>` (Q1–Q205 without Q14–Q17 and Q159) plus `Q-P1`..`Q-P3`. The tag is always `// q: Qnnn` (one or more ids). Headers are scanned in test areas only: `tests/runner/`, `tests/unit/` and `tests/cli/` are skipped (the runner fixtures carry `// q:` lines of their own). **Due map:** every milestone lists the rows it commits to cover as `Qn due Mk` lines in its own `tests/qrows.d/<milestone>.txt` (written by one designated task per milestone, normally with `Mk` = that milestone); a row is due at the earliest milestone that declares it, and a row declared nowhere is due at M10. `n/a` waivers (`Qn n/a REASON`) may appear in any `qrows.d` file; the tracked `tests/qrows.txt` holds only global `n/a` waivers and is created empty. It exits non-zero when a `// q:` header or a waiver/due line names a row that is not in the spec, and, with `STRICT=1 DUE=Mk`, when a row due at or before milestone `Mk` has no test. `make qindex` prints the generated mapping `Qn: tests...`. It also prints, informationally, the `E` codes of the §15.2 table (119 today) with no `err_*` test.

### Docs (M0a, M0c)

12. `compiler/docs/` holds `architecture.md` (M0c), `testing.md` (the normative runner conventions, M0a), `spec-issues.md` with its entry format and the open questions of this plan (M0a), and placeholders `interface-format.md`, `sir.md`, `core-format.md` (M0a). Each placeholder states its owner milestone, what the spec already fixes with section references, and `Status: placeholder`.

### Base containers (M0b)

13. `vec.h` provides a header-only growable array: `VEC(T)`, `vec_push`, `vec_pop`, `vec_reserve`, `vec_clear`, `vec_free`, with growth by doubling through `xrealloc`. It compiles without warnings in C11 under `-Wpedantic` with GCC and Clang (no statement expressions, no `typeof`).
14. `map.h`/`map.c`: a hash map with a caller-supplied hash and equality, constructors for pointer/integer keys and NUL-terminated string keys, replace-on-put, delete, and **iteration in insertion order** (so output that depends on iteration, such as `.sci` text and diagnostics, is deterministic). Growth keeps entries valid across rehash.
15. `hash.h`/`hash.c`: `hash_bytes`, `hash_u64`, `hash_combine` and SHA-256 (`Sha256` init/update/final and `sha256_hex`) matching the FIPS 180-4 test vectors for `""`, `"abc"`, the 448-bit two-block message and one million `a` (modules-and-tooling.md §5 requires a SHA-256 hash for embed records).
16. `json.h`/`json.c`: `json_escape` and `json_str` write JSON strings with the escapes of compiler-base.md Requirement 8 and the invalid-UTF-8 rule already in `diag.c` (each invalid byte becomes `\ufffd`). `diag.c` calls it, and `tests/unit/test_diag.c` passes unchanged.
17. `lint.h`/`lint.c`: the lint table (`implicit_drop` default `note`; `unused_scope_result` and `unwaited_child` default `warn`), the levels `allow`, `note`, `warn`, `deny`, and parsing of `NAME=LEVEL`. An unknown name or level is reported by `lint_parse` returning false.
17a. `strbuf.h`/`strbuf.c`: a growable string builder `Sb` (`sb_init`, `sb_putc`, `sb_puts`, `sb_putn`, `sb_printf`, `sb_str` (NUL-terminated, valid until the next write), `sb_len`, `sb_clear`, `sb_free`) over `xrealloc`. Used by M2 (compile-time strings, `.sci` writing) and M6 (C emission).
17b. `codes.h`: one enumerator `E_nnn = nnn` per diagnostic code of the `language.md` §15.2 table (E001–E699 by range; 119 rows today, taken from the table rather than hard-coded), each with the table's short title as a comment, plus `DIAG_CODE_COUNT` (equal to the §15.2 table count) and a separate `#define E_399 399` for the provisional Q190 code (`start`/`spawn` outside a scope and unregistered M3 hook defaults, outside `DIAG_CODE_COUNT`). Every milestone emits codes through these names; no milestone defines its own code constants (M2's `diag_codes.h` becomes a list of M2's message helpers, not of numbers).

### Diagnostics API (M0b)

18. `diag_add` returns a `DiagId`. `diag_note(d, id, at, fmt, ...)` attaches a note with its own position. `diag_fix(d, id, from, to, repl, msg)` attaches one machine-applicable replacement (`from == to` inserts). A `DIAG_NONE` id is accepted by both and does nothing. Ids stay valid until `diags_print`, which sorts. **Notes are only ever attached with `diag_note`**: a later milestone never emits a note as a separate `diag_add(..., SEV_NOTE, ...)` (that prints `note: E000` and sorts away from its primary). A stand-alone note with no primary (for example "too many errors, stopping") is attached to the last diagnostic emitted.
19. `diag_lint(d, lint, at, fmt, ...)` emits by the level in force: `allow` drops it (returns `DIAG_NONE`), `note` gives severity note, `warn` severity warning, `deny` severity error. `diags_set_lint` sets a level, `diags_lint_level` reads it. `diags_count(d, SEV_ERROR)` counts denied lints.
20. Output. Human form (existing line unchanged for coded diagnostics): attached notes follow as `  PATH:L:C: note: MSG`, a fix as `  PATH:L:C: fix: MSG (replace L:C..L2:C2 with "TEXT")`, a lint as `PATH:L:C: warning: [NAME]: MSG`. JSON form: a diagnostic without notes, fix or lint prints byte for byte what it prints now. With notes: `"notes":[{"message":"...","span":{"file":"...","line":L,"col":C}}]`. With a fix: `"fix":{"message":"...","span":{...},"end":{"line":L,"col":C},"replacement":"..."}`. A lint has `"code":null,"lint":"NAME"` in place of the code string.

### Driver (M0c)

21. `safec --version` prints one line `safec 0.1.0` and exits 0. `safec --help` prints usage and exits 0. `safec --list-lints` prints one `NAME LEVEL` line per lint with the level after `--lint` overrides.
22. `safec [--json] [--lint NAME=LEVEL]... [COMMAND] FILE.sc...` resolves `COMMAND` through the command table of `cmds.c` (Interfaces; default `compile` when the first argument is not a command name). In M0, `compile` and `check` load each file into the `SrcMap` (a file that cannot be read gives `safec: error: cannot read PATH: REASON` on stderr and exit 2), run the stage table (empty in M0), print the diagnostics sorted (human form on stderr, NDJSON on stdout with `--json`) and exit 0 with no error, 1 with at least one error (including a denied lint), 2 for a usage or I/O failure; `build`, `link` and `test` print `safec: error: COMMAND: not implemented` and exit 2. An unknown flag, an unknown lint name or level, or no input file is a usage failure.
23. `--inject-diag SEV:CODE:OFFSET:MESSAGE` (repeatable; `SEV` = `error`|`warning`|`note`; `CODE` = number or `Ennn`; for lints `lint:NAME:OFFSET:MESSAGE`) adds a diagnostic at a byte offset of the first input file. It exists so the CLI, the runner and later pipeline-level tests can produce real diagnostics before the front end exists. The message may contain `:`. An offset greater than the file length is a usage failure (exit 2), because `srcmap_linecol` does not range-check.
24. `tests/cli/run.sh` exercises Requirements 21 to 23 with the real binary, including `--json` with a note and a fix, every lint level, CRLF and tab columns (Q153), and every exit code. No leak or sanitizer report (ASan with leak detection is part of the default `SAN`).
25. `docs/architecture.md` documents pipeline stages, directory ownership, the include-path rule, how to add a stage, flag, lint, test area, and the decisions D1 to D6 below.

## Design / Approach

### Decisions

**D1. Which containers now (the "decide and justify" of the brief).**

| Item | Decision | Why |
|---|---|---|
| `vec.h` | yes, header-only macros | M1 needs token and node-list arrays, M2 to M5 everywhere. Without it each file repeats the 6-line grow pattern already copied three times in `base/`. Header-only so it works for any element type without a code generator. |
| `map.h`/`map.c` | yes | M2 scope and module tables, M3 hash-consed types (parent "Key data structures": equality is pointer equality), M4 satisfaction index by requirement and head. Insertion-ordered iteration is mandatory: `.sci` files are diffable text (parent Decision 4) and mangled names and diagnostics must not depend on pointer values or hash seeds. Implementation: an entry vector plus an open-addressing index of entry numbers (like a Python dict); deleted entries leave a hole that is skipped by iteration and compacted at rehash. |
| `hash.h`/`hash.c` | yes, 64-bit hash plus SHA-256 | `map_new_str` and `hash_combine` for hash-consing now; SHA-256 is required by modules-and-tooling.md §5 (embed records, interface and source hashes, the configuration hash Q158). It has no dependencies and known test vectors, so it costs one independent task and takes SHA-256 off the M2 critical path. |
| `json.h`/`json.c` | writer only (escape and quoted string) | It moves the escape code out of `diag.c` so `--json` for diagnostics, the build report (§5), `safec test` and future reports share one implementation. No reader: `.sci` is text (Decision 4), target files are `key = value` (§5), the core-file format is open (M7). If M7 chooses JSON it adds `json_parse`. |
| `strbuf.h`/`strbuf.c` | yes | M2 (`meta` strings, `.sci` writer) and M6 (C emission) both need one; providing it once in M0 stops each of them adding its own. |
| `Set`, arena-backed vec | no | No consumer identified in M1 to M3. |

**D2. Include and library layout.** A header includes headers of **its own directory by bare name** (`ast.h` includes `"tok.h"`; base headers include `"base.h"`, as today; this works through same-directory lookup) and headers of **other directories as `"dir/x.h"`** (`"syntax/ast.h"`, `"sema/hir.h"`). Base headers may also be included by bare name from anywhere. The compile flags are `-Isrc -Isrc/base` and no fragment adds another `-I`. `libbase.a` holds `src/base/*.c`; `libcomp.a` holds the rest of `src/*/*.c` except `src/driver/main.c`; `build/safec` = `main.o` + `libcomp.a` + `libbase.a`. Unit tests are `$(B)/unit/test_X` and link `libcomp.a libbase.a`. One archive for all non-base code keeps the Makefile free of per-directory rules; no milestone adds a per-directory archive for `src/` (for example no `libsyntax.a`); the directories are a source-organisation rule, not a link-time layering (no cyclic-dependency enforcement is promised). The runtime (`runtime/`, M6) is not under `src/` and builds its own archives from its fragments.

**D3. Runner implementation: POSIX sh plus awk.** Same as the prototype's runners, no new dependency (jq is not assumed). NDJSON lines are produced by our own writer with a fixed key order and escaped quotes, so a small awk script reads the top-level object (`code`, `lint`, `severity`, the first `span`) reliably, and ignores the nested notes and fix. Scripts avoid bashisms (`local`, `[[ ]]`, arrays) so they run under `dash`.

**D4. The Q-row index is derived, not hand-edited.** The Testing strategy says `tests/qrows.txt` maps each row to its tests. A tracked file listing every test per row would be edited by every worker that adds a test, so parallel `/execute` tasks would conflict on it at every barrier. The source of truth is the `// q: Q12 Q40` header in each test; `make qindex` prints the mapping. What cannot be derived lives in one file per milestone, `tests/qrows.d/<milestone>.txt`, written by that milestone's single designated task: `Qn due Mk` for the rows the milestone commits to cover (this is the due map that `STRICT=1 DUE=Mk` checks; a row declared nowhere is due at M10) and `Qn n/a REASON` for rows with no observable effect. `tests/qrows.txt` keeps only global `n/a` waivers. `make qcheck` cross-checks all of them. This deviates from the parent's wording but keeps its purpose (user decision, 2026-12-07); the parent plan's Testing strategy should be updated to match.

**D5. Diagnostics channel and exit codes.** The spec fixes neither. Decided (user, 2026-12-07): human diagnostics on stderr; `--json` writes NDJSON to stdout (a machine channel that does not mix with stderr noise, like `cargo --message-format=json`); exit 0/1/2 as in Requirement 22 (the prototype used 0/1). One function in `pipeline.c` selects the stream. Logged as spec issue SI-006 with the decision.

**D6. `diag.c` is split by concern so the work parallelises.** The private struct moves to `diag_int.h`. `diag.c` keeps creation, sorting and printing; `diag_note.c` has `diag_note` and `diag_fix`; `diag_lint.c` has the lint level state and `diag_lint`; `json.c` has escaping.

### Shapes of the new diagnostic data

```
struct DiagNote { Pos at; char *msg; };
struct DiagFix  { bool set; Pos from, to; char *repl, *msg; };
struct Diag     { Severity sev; unsigned code; int lint; /* -1: coded */ Pos at; size_t seq;
                  char *msg; struct DiagNote *notes; size_t nnotes, capnotes; struct DiagFix fix; };
struct Diags    { const SrcMap *m; struct Diag *v; size_t n, cap; LintLevel lint[LINT_COUNT]; };
```

JSON, for a lint with a note and a fix:
```
{"code":null,"lint":"implicit_drop","severity":"warning","message":"drop of x inserted at end of branch","span":{"file":"a.sc","line":4,"col":5},"notes":[{"message":"x moved here","span":{"file":"a.sc","line":3,"col":9}}],"fix":null}
```

### Runner design

Files, each one task: `tests/run.sh` (dispatcher, `-j` through `xargs -P`, self-test mode), `tests/lib/one.sh` (runs one test, prints one result line), `tests/lib/mode.sh` (how `safec` is invoked per mode), `tests/lib/check.sh` (compares results to directives), `tests/lib/hdr.awk` (directive reader), `tests/lib/diags.awk` (NDJSON reader), `tests/qcheck.sh`. Per-test temp files live in one `mktemp -d` per test, so tests can run in parallel.

Modes (a one-word file `tests/<area>/mode`, default `check`, overridable per test with `// mode:`). Only `tests/lib/mode.sh` knows the command lines:

| mode | command run for `FILE` | what `ok_` means |
|---|---|---|
| `parse` | `safec --json --parse-only FILE` | exit 0, no error or warning diagnostics beyond `// warn:` |
| `check` | `safec --json --check FILE` | same |
| `compile` | `safec --json compile FILE` (output into the temp dir) | same, and the C compiles with `$CC -std=c99 -Wall -Wextra -pedantic -Werror -c` |
| `run` | `safec --json build FILE -o PROG`, then `PROG ARGS < STDIN` | build clean; exit equals `// exit:` (default 0); stdout equals the `// run:` lines |

`parse` and `check` flag spellings are the prototype's and are provided by M1 and M2. `compile` and `run` are provisional: M6 fixes the real command lines in `mode.sh`, and sanitizer flags reach the C compiler through `SAFEC_CFLAGS` (documented in `testing.md`). M6 owns `--cc-flag`, `SAFEC_CFLAGS`, the floating-point flag policy and E409 (R4-2, R4-8). `// dump: KIND` runs `safec --dump-KIND FILE` (no `--json`) and compares stdout to `NAME.KIND` next to the test (parent Testing strategy: `--dump-ast`, `--dump-hir`, `--dump-sir`).

Test kinds:
- `ok_`: exit 0; no `error` and no `warning` diagnostic other than those listed with `// warn:`; notes are checked only when listed. Then the mode's run checks.
- `err_`: exit 1; the multiset of `error`-severity diagnostics equals the `// expect:` lines exactly (warnings and notes are ignored unless listed). So several `// expect:` lines make a multi-error test, as `multi_*` did in the prototype.
- `trap_`: builds clean; the program ends with status 134 (SIGABRT as seen by `sh`, "the exit status of `abort`", language.md §14.4) and its first stderr line matches `FILE:LINE:COL: trap: KIND…` (§14.4, Q172) where KIND is the `// trap:` value used as a prefix. KIND is a prefix because the spec examples differ (SI-004).
- A per-test limit of `TIMEOUT` seconds (default 20, `timeout(1)`) turns a hang into `FAIL … timeout`.

Directive syntax (full text in `docs/testing.md`):

```
// expect: E105 line 7                      error, code at line (repeatable)
// expect: E001 line 3 col 5 file util.sc   optional col and file (default file: the test entry)
// expect: lint:implicit_drop line 9        denied lint
// warn: E303 line 4                        warning (or note with `note:`), code or lint:NAME
// run: hello                               one expected stdout line (repeatable; `// run:` alone = empty line)
// args: a b      // stdin: line (repeatable)     // exit: 3
// trap: index                              (trap_ tests)
// flags: --lint implicit_drop=warn         extra safec flags
// mode: check                              override the area mode
// dump: ast                                golden compare with NAME.ast
// skip: reason                             not run, counted
// xfail: reason                            known failure: a FAIL is reported as XFAIL (not a failure), a PASS as XPASS (a failure)
// requires: std/vec std/io                 SKIP with that reason while a listed std unit is missing
// files: data.txt in/b.txt                 copied from the test directory into the run directory first
// bindings: single posix                   run once per value with --thread-binding=VALUE; each run is a result line
// timeout: 60                              per-test limit in seconds (default TIMEOUT)
// q: Q12 Q40                               Annex A rows this test covers
```

The summary line always has four fields, `conformance: P passed, F failed, S skipped, X xfail` (X = 0 when none), and every fixture's `expected.txt` ends with that line.

Non-empty stderr is never a failure by itself: diagnostics in human form go to stderr (D5), and `// dump:` runs (no `--json`) read only stdout. `check_ok` decides from the exit status and the NDJSON on stdout.

### Conventions for all new code

C11, short Unix names, no obvious comments, never name plan files in code or comments, no dependency beyond libc and POSIX, `-Werror` clean on GCC and Clang. Shell: POSIX sh, `set -u`, quoting, no bashisms. A test file name says what it covers (`test_map.c`).

### What is kept from the prototype runners

The leading-comment header with the expected code and line (`// expect: E1xx line N`, `tests/grammar/run.sh`); `ok_`/`err_` prefixes; one result line per test with `PASS`/`FAIL name: reason` and a final `N passed, M failed` line; `SAFEC` env override (`${SAFEC:-$root/build/safec}`); a `mktemp -d` with a trap for cleanup; the sanitizer pass idea (`tests/san/run.sh`) now built into the default `SAN`; golden `.dump` files next to `ok_` tests; `multi_*` multiple expectations on one file; the C99 check of generated code with `-std=c99 -Wall -Wextra -pedantic -Werror` (`tests/m3/run.sh`). Not kept: one `run.sh` per directory (replaced by one driver), human-text error parsing (`"FILE:N: syntax error[E1xx]"`, replaced by NDJSON), the per-suite call list in the Makefile.

## Interfaces

### Headers owned by M0 (all under `compiler/src/`)

Already present and unchanged: `base/base.h`, `arena.h`, `intern.h`, `srcmap.h`.

`base/vec.h` (header-only):
```c
#define VEC(T) struct { T *v; size_t n, cap; }
static inline void *vec_grow_(void *v, size_t *cap, size_t need, size_t esz);  /* xrealloc, doubling */
#define vec_reserve(vp, k)  ((vp)->v = vec_grow_((vp)->v, &(vp)->cap, (vp)->n + (k), sizeof *(vp)->v))  /* wrapped so it is one statement */
#define vec_push(vp, x)     do { vec_reserve(vp, 1); (vp)->v[(vp)->n++] = (x); } while (0)
#define vec_pop(vp)         ((vp)->v[--(vp)->n])
#define vec_last(vp)        ((vp)->v[(vp)->n - 1])
#define vec_clear(vp)       ((vp)->n = 0)
#define vec_free(vp)        do { free((vp)->v); (vp)->v = NULL; (vp)->n = (vp)->cap = 0; } while (0)
```
A zero-initialised `VEC(T)` is empty and valid. Typical use: `typedef VEC(Sym) SymVec;`.
The `vp` argument of every macro is evaluated more than once, so it must be free of side effects (`vec_push(&a[i++], x)` is wrong); `vec.h` states this in its header comment. The design cannot avoid it without statement expressions.

`base/map.h`:
```c
typedef struct Map Map;
typedef uint64_t (*MapHash)(const void *key);
typedef bool (*MapEq)(const void *a, const void *b);
Map *map_new(MapHash h, MapEq eq);
Map *map_new_ptr(void);                       /* keys compared as pointer values */
Map *map_new_str(void);                       /* keys are NUL-terminated strings; not copied */
#define MAP_KEY(n) ((const void *)(uintptr_t)(n))   /* integer and Sym keys */
void *map_get(const Map *m, const void *key);       /* NULL if absent */
bool map_has(const Map *m, const void *key);
void map_put(Map *m, const void *key, void *val);   /* insert, or replace keeping position */
bool map_del(Map *m, const void *key);
size_t map_count(const Map *m);
bool map_next(const Map *m, size_t *it, const void **key, void **val);  /* *it starts at 0; insertion order */
void map_free(Map *m);                               /* does not free keys or values */
```

`base/hash.h`:
```c
uint64_t hash_bytes(const void *p, size_t n);     /* FNV-1a 64 */
uint64_t hash_u64(uint64_t x);                    /* splitmix64 finaliser */
uint64_t hash_combine(uint64_t a, uint64_t b);
typedef struct { uint32_t h[8]; uint64_t len; uint8_t buf[64]; size_t nbuf; } Sha256;
void sha256_init(Sha256 *c);
void sha256_update(Sha256 *c, const void *p, size_t n);
void sha256_final(Sha256 *c, uint8_t out[32]);
void sha256_hex(const uint8_t d[32], char out[65]);   /* lowercase, NUL-terminated */
```

`base/json.h`:
```c
void json_escape(FILE *out, const char *s);   /* string body, no quotes; control bytes, quote, backslash; invalid UTF-8 byte -> \ufffd */
void json_str(FILE *out, const char *s);      /* "..." */
```

`base/lint.h`:
```c
typedef enum { LINT_ALLOW, LINT_NOTE, LINT_WARN, LINT_DENY } LintLevel;
#define LINT_LIST(X) \
    X(IMPLICIT_DROP, "implicit_drop", LINT_NOTE) \
    X(UNUSED_SCOPE_RESULT, "unused_scope_result", LINT_WARN) \
    X(UNWAITED_CHILD, "unwaited_child", LINT_WARN)
typedef enum {
#define X(id, name, lvl) LINT_##id,
    LINT_LIST(X)
#undef X
    LINT_COUNT
} LintId;
const char *lint_name(LintId id);
LintLevel lint_default(LintId id);
const char *lint_level_name(LintLevel lv);                       /* "allow" "note" "warn" "deny" */
bool lint_find(const char *name, LintId *out);
bool lint_parse(const char *spec, LintId *id, LintLevel *lv);    /* "NAME=LEVEL" */
```
A new lint is one row in `LINT_LIST`.

`base/diag.h` (additions; existing declarations stay):
```c
typedef size_t DiagId;
#define DIAG_NONE ((DiagId)-1)
DiagId diag_add(Diags *d, Severity sev, unsigned code, Pos at, const char *fmt, ...);   /* was void */
void diag_note(Diags *d, DiagId id, Pos at, const char *fmt, ...);
void diag_fix(Diags *d, DiagId id, Pos from, Pos to, const char *repl, const char *msg);
DiagId diag_lint(Diags *d, LintId lint, Pos at, const char *fmt, ...);
void diags_set_lint(Diags *d, LintId lint, LintLevel lv);
LintLevel diags_lint_level(const Diags *d, LintId lint);
```
`base/diag_int.h`: the private structs above, included only by `diag*.c`.

`driver/version.h`: `#define SAFEC_VERSION "0.1.0"`.

`driver/options.h`:
```c
typedef struct {
    const char *cmd;                         /* a command name of cmd_table, or NULL (= "compile") */
    const char **files; size_t nfiles;
    const char **inject; size_t ninject;     /* --inject-diag specs */
    bool json, help, version, list_lints;
    bool lint_set[LINT_COUNT]; LintLevel lint[LINT_COUNT];
    /* M1 */
    /* M2 */
    /* ... one marked section per milestone, M1 to M10 */
} Options;
typedef bool (*OptFn)(Options *o, const char *arg, FILE *err);   /* false: usage error, message on err */
typedef struct { const char *name; bool takes_arg; OptFn fn; const char *help; } OptRow;
int options_parse(Options *o, int argc, char **argv, FILE *err);   /* 0 ok; 2 usage error, message already on err */
void options_usage(FILE *out);
void options_free(Options *o);
```
Flags live in one table `static const OptRow opt_table[]` in `options.c`, so M1 and later add rows (`--parse-only`, `--dump-ast`, `--target`, ...) without touching the parsing loop. **Extension rule:** a milestone that adds flags edits `options.h` (fields in its own marked section of `Options`), `options.c` (rows and their small handler functions) and, if needed, `pipeline.c` (Stage rows) and `cmds.c` (command rows), all in **one designated task of its own scaffold batch**, so these shared files are never edited by two tasks of one batch. Plain string or boolean flags use the generic handlers `opt_set_bool` and `opt_set_str` that M0 provides (they take the field's offset through a small wrapper per row).

`driver/cmds.h` (created by M0c; M2 and M6 add rows):
```c
typedef int (*CmdFn)(Session *s);                   /* returns the exit status 0/1/2 */
typedef struct { const char *name; CmdFn run; const char *help; } Cmd;
const Cmd *cmd_find(const char *name);              /* NULL if unknown */
int cmd_unimplemented(Session *s);                  /* "safec: error: NAME: not implemented", exit 2 */
int cmd_pipeline(Session *s);                       /* load files, run the Stage table, print; = pipeline_run */
```
The table `cmd_table[]` lives in `cmds.c` with the rows `compile` (`cmd_pipeline`), `check` (`cmd_pipeline`), `build`, `link`, `test` (`cmd_unimplemented`). Later milestones replace a row's function and add rows in their designated scaffold task, with the code in their own `cmd_X.c` file: M2 points `check` and `compile` at `cmd_check.c`/`cmd_compile.c`; M6 points `build` and `link` at `cmd_build.c`/`cmd_link.c` and adds `demangle`; M10 points `test` at its runner. `main.c` only parses options, finds the command and calls it; nobody edits `main.c` after M0c.

`driver/session.h`:
```c
typedef struct { const Options *opt; Arena *arena; Interner *in; SrcMap *map; Diags *diags; } Session;
Session *sess_new(const Options *opt);      /* applies opt->lint overrides to diags */
bool sess_load(Session *s, const char *path, FileId *out);   /* false: message printed on stderr */
void sess_free(Session *s);
```

`driver/pipeline.h`:
```c
typedef int (*StageFn)(Session *s, FileId root);     /* 0 continue, non-zero stop (diagnostics already added) */
typedef struct { const char *name; StageFn run; } Stage;   /* the table ends with { NULL, NULL } */
int pipeline_run(Session *s);               /* load, inject, run stages per file, print diagnostics; returns exit status 0/1/2 */
```
M1 adds `{"parse", stage_parse}` to the table in `pipeline.c`; M2 adds resolve; and so on.

`driver/inject.h`:
```c
typedef struct { bool lint; Severity sev; unsigned code; LintId id; uint32_t off; char *msg; } Inject;
bool inject_parse(const char *spec, Inject *out, char *err, size_t errn);
void inject_apply(Diags *d, FileId f, const Inject *in);
void inject_free(Inject *in);
```

### Contracts of the shell scripts (written in `docs/testing.md` by task a02, so the parallel tasks agree)

- `hdr.awk`: reads one `.sc` file; stops at the first line that does not start with `//`; for each `// KEY: VALUE` prints `KEY<TAB>VALUE` (value trimmed, may be empty).
- `diags.awk`: reads NDJSON; prints `SEVERITY<TAB>ID<TAB>FILE<TAB>LINE<TAB>COL` per top-level object, where `ID` is the `E` code or `lint:NAME`. Nested notes and fix are ignored.
- `mode.sh`: defines `mode_exec MODE SRC TMP FLAGS...`; writes `TMP/c.out`, `TMP/c.err`, `TMP/c.rc` for the `safec` run (`c.out` holds the NDJSON, or the dump with `dump`) and, for `run`, `TMP/p.out`, `TMP/p.err`, `TMP/p.rc`.
- `check.sh`: defines `check_ok`, `check_err`, `check_trap` taking `TMP` and the header file; each prints nothing on success and one reason line on failure and returns 1.
- `one.sh AREA_DIR TESTPATH`: prints exactly one `PASS|FAIL|SKIP area/name[: reason]` line; exit 0 unless the script itself is broken (exit 2).
- Environment of `run.sh`/`one.sh`: `SAFEC` (default `build/safec`), `CC` (default `cc`), `TIMEOUT` (20), `SAFEC_CFLAGS` (passed through for M6).
- `SAFEC_REPO`: the repository root (exported by the make targets; scripts run by hand default it to `$(cd "$(dirname "$0")/../.." && pwd)` from `compiler/tests/`). `qcheck.sh` and later scripts that read `spec/` or `book/` use it.
- Stub `fake_safec` (self-test only) reads the source named on its command line and acts on lines `// fake-diag: <one NDJSON line>`, `// fake-exit: N`, `// fake-dump: TEXT`, `// fake-prog-out: TEXT`, `// fake-prog-err: TEXT`, `// fake-prog-exit: N`; in `build` mode it writes `PROG` as a shell script that prints those. Each self-test area has an `expected.txt` with the exact result lines the runner must print for it.

### Consumed from earlier milestones

Nothing. M0 is the first milestone. Existing `base/` headers are consumed as listed in the brief.

### Provided to later milestones (so they can plan against it)

- M1: `Stage` table in `pipeline.c`; flag table in `options.c` and `Options` sections in `options.h`; `tests/run.sh` with `// dump: ast`; `vec.h` for token and node lists; `diag_note`/`diag_fix` for parse diagnostics (notes only through `diag_note`, Requirement 18); `codes.h` for E100–E117. M1 adds the `parse` mode and creates `tests/lex/` and `tests/grammar/` with `mode` = `parse`. M1 tasks that touch the driver or run `build/safec` need M0c; the rest of M1a needs only M0a and M0b.
- M2: `map.h` (scopes, module tables), `hash.h` (SHA-256 for source, interface and embed hashes), `strbuf.h`; option rows (`--target`, `-I`, ...) in `options.c`/`options.h`; the `check` and `compile` rows of `cmd_table` pointed at its own `cmd_check.c`/`cmd_compile.c`. M2 does not create `main.c` or `cmds.h`.
- M3 and later: `diag_lint`, the lint table (M5 adds `--explain-drops`, raises `implicit_drop` and owns the `unreachable_code` row); `make qcheck` with `STRICT=1 DUE=Mk` as a milestone exit gate, against the due lines each milestone writes in its own `tests/qrows.d/<milestone>.txt`.

**Driver map (who adds what to `src/driver/`).** M0c creates `main.c`, `options.h`/`options.c` (flag table), `pipeline.h`/`pipeline.c` (Stage table), `cmds.h`/`cmds.c` (command table), `session.c`/`session.h`, `inject.h`/`inject.c`, `version.h`. Nobody edits `main.c` after M0c. Later milestones add fields to their section of `Options` and rows to the flag, Stage and command tables, each in one designated task of their own scaffold batch, and put their code in their own files. M2 adds `cmd_check.c`, `cmd_compile.c` and points the `check`/`compile` rows at them; M6 adds `cmd_build.c`, `cmd_link.c`, `cmd_demangle.c` and the target, C-compiler, FP-flag, link-check and linker-message files (`target.h`, `ccdrv.h`, `ccprobe.c`, `ccflags.c`, `ldmsg.c`, `unit_pipe.c`, `sumry.c`, ...) and points the `build`/`link`/`demangle` rows at them (and stubs `cmd_test.c`); M7 adds the `proof` Stage row and hooks into M6's `unit_pipe.c`/`lchk_*`; M8 adds `bindtab.c`, `src/caps/`, its edits to M6's driver files, and its flag rows (`--thread-binding`, `--os-binding`, `--gc-binding`, `--math-binding`, `--check-target`); M10 fills `cmd_test.c`.

**Build layout contract** (every milestone's tasks and "done when" commands follow it):
- One archive per tree: `$(B)/libbase.a` (`src/base/*.c`) and `$(B)/libcomp.a` (every other `src/*/*.c` except `src/driver/main.c`), picked up by wildcard. A milestone adds `.c` files and directories under `src/` and gets them built with no fragment. No other archive is built from `src/`.
- Objects: `src/<dir>/<name>.c` → `$(B)/obj/<dir>/<name>.o`, archived as member `<dir>__<name>.o`. Basenames may repeat across directories (several milestones have `lit.c`, `closure.c`, `report.c`, …); within one directory they are unique.
- Unit tests: `tests/unit/test_X.c` → `$(B)/unit/test_X`, linked with `libcomp.a libbase.a`. Run one: `make -C compiler test-unit ONLY=test_X`. Run all: `make -C compiler test-unit`. Extra test sources shared by several unit tests are headers in `tests/unit/` (for example M3's `tyfix.h`).
- The compiler: `make -C compiler` builds `$(B)/safec`. A conformance area runs with `sh compiler/tests/run.sh AREA` (or `make -C compiler test-conf`).
- A fragment `mk/<area>.mk` may define new rules and append to `ALL_TARGETS` (more things `all` builds: tools such as M1's `$(B)/tools/scparse`, built from `tools/<name>.c` linked with `$(LIBCOMP) $(LIBBASE)`) and `TEST_TARGETS` (phony targets `make test` runs, such as a script suite). The Makefile provides `B`, `CC`, `CFLAGS`, `LDFLAGS`, `LIBCOMP`, `LIBBASE` and `SAFEC_REPO` to fragments. A fragment does not change `CFLAGS`, add include paths, or build objects from `src/`. Runtime fragments (`mk/runtime.mk`, `mk/rt_*.mk`, M6, M8, M9) build archives from `runtime/`, which is outside this rule. A runtime fragment adds its test targets to `TEST_TARGETS` under the family name `test-rt-<family>` (for example M8's `test-rt-math`, M10's `test-rt-dyn`); the Makefile defines `test-rt`, which runs every `test-rt-*` in `TEST_TARGETS`, and each accepts `ONLY=test_X` like `test-unit`.

**Makefile rule.** Only M0 edits `compiler/Makefile`. Later milestones add `mk/<area>.mk` fragments (Requirement 2).

**Runner rule.** Later milestones add test areas (`mode` file plus tests), new modes through one designated task editing `tests/lib/mode.sh`, waivers in `tests/qrows.d/<milestone>.txt`, and nothing else in `tests/run.sh`, `tests/lib/` or `tests/qcheck.sh` (Requirement 7).

### Assumed from MK

None. Things later plans follow: (a) modes are added in `mode.sh` by one designated task per milestone (M1 `parse`, M2 `check`/`script`, M6 `compile`/`run`, M7 `proof`/`judge`, M10 `testmode`); (b) milestone plans that say they add a test directory add only `mode` plus test files, and put their `due` and `n/a` lines in their own `tests/qrows.d/<milestone>.txt` in a single designated task; (c) the build layout contract and the driver map above.

## Execution plan

Three stages. **M0a and M0b run at the same time**: they share no file (M0a: Makefile, `tests/*` except `tests/unit`, `ci.sh`, `docs/`; M0b: `src/base/`, `tests/unit/`). M0c starts after both are merged, because the driver uses `lint.h`/`diag.h`/`json.h` (M0b) and the Makefile structure and `ci.sh` (M0a). Each stage ends with `make -C compiler test` green. M0b's unit tests use `make -C compiler test`, which works against both the old and the new Makefile.

Rules: no two tasks of a batch touch one file; only `[scaffold]` tasks edit the Makefile or shared headers; `docs/spec-issues.md` is edited only by task a11 here and, in later milestones, by one designated task per stage.

### Stage M0a: build system, runner, CI, docs (shell, make, markdown). Pool: 5. Max width 10.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| a01 | scaffold | EDIT `compiler/Makefile` (B/OPT/SAN/CC vars, `-Isrc -Isrc/base`, `-MMD -MP`, `libbase.a`, `libcomp.a`, unit rule to `$(B)/unit/`, targets `test`, `test-unit` (with `ONLY=test_X`), `test-conf`, `qcheck`, `qindex`, `clean`, exported ASan/UBSan options and `SAFEC_REPO`, variables `LIBCOMP`/`LIBBASE` for fragments, `TEST_TARGETS`/`ALL_TARGETS`, a `test-rt` target running every `test-rt-*` in `TEST_TARGETS`, objects in `$(B)/obj/<dir>/` archived as `<dir>__<name>.o`, and a final `-include mk/*.mk`); CREATE `compiler/mk/README` (the build layout contract of Interfaces) | none | `make -C compiler clean all test-unit && make -C compiler test-unit ONLY=test_arena`; with throwaway `src/zz1/dup.c` and `src/zz2/dup.c` (removed afterwards), `ar t build/libcomp.a` lists both `zz1__dup.o` and `zz2__dup.o` |
| a02 | scaffold | CREATE `compiler/docs/testing.md` (normative directives incl. `xfail`, `requires`, `files`, `bindings`, `timeout`; how a mode declares mode-specific keys; the four-field summary line; `SAFEC_REPO`; stderr is not a failure; modes and who adds them; test kinds; script contracts, env vars; self-test stub format; qrows and `qrows.d/<milestone>.txt` format (`due` and `n/a` lines, the due map); how to add an area) | none | `test -s compiler/docs/testing.md` |
| a03 | code-1 | CREATE `compiler/tests/lib/hdr.awk` | a02 | `printf '// expect: E001 line 3\n// q: Q1\nx\n// no\n' \| awk -f compiler/tests/lib/hdr.awk` prints two TSV lines |
| a04 | code-1 | CREATE `compiler/tests/lib/diags.awk` | a02 | feed one NDJSON line with a note and a fix; prints one TSV line (checked by hand in the task) |
| a05 | code-1 | CREATE `compiler/tests/lib/mode.sh` | a02 | `sh -n compiler/tests/lib/mode.sh` |
| a06 | code-1 | CREATE `compiler/tests/lib/check.sh` | a02 | `sh -n compiler/tests/lib/check.sh` |
| a07 | code-1 | CREATE `compiler/tests/lib/one.sh` | a02 | `sh -n compiler/tests/lib/one.sh` |
| a08 | code-1 | CREATE `compiler/tests/run.sh` | a02 | `sh compiler/tests/run.sh` prints `conformance: 0 passed, 0 failed, 0 skipped, 0 xfail` and exits 0 |
| a09 | code-1 | CREATE `compiler/tests/qcheck.sh` (due map from `qrows.d/*.txt`, skips `tests/runner`, `tests/unit`, `tests/cli`, warns on unknown header keys), `compiler/tests/qrows.txt` (empty), `compiler/tests/qrows.d/.keep` | a02 | `sh compiler/tests/qcheck.sh` exits 0 and reports 203 rows, 0 covered |
| a10 | code-1 | CREATE `compiler/ci.sh` | a01, a02 | `sh -n compiler/ci.sh` |
| a11 | code-1 | CREATE `compiler/docs/spec-issues.md` (entry format; SI-001..SI-009 from Open questions below) | none | `test -s compiler/docs/spec-issues.md` |
| a12 | code-1 | CREATE `compiler/docs/interface-format.md`, `compiler/docs/sir.md`, `compiler/docs/core-format.md` (placeholders with owner milestone and spec facts: modules-and-tooling.md §5 interface contents, parent "Key data structures", rules.md §D.3) | none | `test -s` on each of the three |
| a13 | code-2 | CREATE `compiler/tests/runner/fake_safec` | a03..a08 | `sh -n compiler/tests/runner/fake_safec` |
| a14 | test | CREATE `compiler/tests/runner/cases/ok/*`, `.../err/*` and each area's `mode` and `expected.txt` (ok with warn/note, multi-expect, col, file; err wrong line, missing, extra) | a13 | `sh compiler/tests/run.sh --selftest ok err` |
| a15 | test | CREATE `compiler/tests/runner/cases/trap/*`, `.../run/*` (args, stdin, exit, run lines, skip, timeout, xfail/xpass, requires, files, bindings) with `mode` and `expected.txt` | a13 | `sh compiler/tests/run.sh --selftest trap run` |
| a16 | test | CREATE `compiler/tests/runner/cases/multi/*` (directory tests with `main.sc`), `.../golden/*` (dump, `--update`), `.../lint/*` (`lint:NAME` expectations) with `mode` and `expected.txt` | a13 | `sh compiler/tests/run.sh --selftest multi golden lint` |
| a17 | review | none (read-only: scripts under dash and bash, docs against behaviour, `make -C compiler test`, `sh compiler/ci.sh --only gcc`) | a01..a16 | `make -C compiler test` |

Widths: scaffold 2, code-1 10, code-2 1 (the stub the self-test cases need), test 3, review 1. 17 tasks.

### Stage M0b: base containers, lint table, diagnostic notes, fixes and lints (C). Pool: 6. Max width 9.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| b01 | scaffold | CREATE `src/base/vec.h` (complete, with the side-effect note), `src/base/map.h`, `src/base/hash.h`, `src/base/json.h`, `src/base/strbuf.h` | none | `make -C compiler` |
| b02 | scaffold | CREATE `src/base/lint.h`, `src/base/diag_int.h`; EDIT `src/base/diag.h` (declarations above); EDIT `src/base/diag.c` only to return the id from `diag_add` so the tree builds | none | `make -C compiler test` (the 4 existing tests still pass) |
| b03 | scaffold | EDIT `tests/unit/harness.h` (add `CHECK_EQ_INT(a, b)` and `CHECK_EQ_U64(a, b)` that print both values) | none | `make -C compiler test` |
| b04 | code-1 | CREATE `src/base/map.c` | b01 | `make -C compiler` |
| b05 | code-1 | CREATE `src/base/hash.c` | b01 | `make -C compiler` |
| b06 | code-1 | CREATE `src/base/json.c` (escape and UTF-8 validation moved from `diag.c`, same behaviour) | b01 | `make -C compiler` |
| b07 | code-1 | CREATE `src/base/lint.c` | b02 | `make -C compiler` |
| b08 | code-1 | EDIT `src/base/diag.c` (use `diag_int.h`, init `lint = -1`, free notes and fix, print notes, fix and lints in both forms, call `json_escape`, remove the local escape code) | b02, b01 | `make -C compiler` |
| b09 | code-1 | CREATE `src/base/diag_note.c` (`diag_note`, `diag_fix`) | b02 | `make -C compiler` |
| b10 | code-1 | CREATE `src/base/diag_lint.c` (`diags_set_lint`, `diags_lint_level`, `diag_lint`, defaults from `lint_default`) | b02 | `make -C compiler` |
| b19 | code-1 | CREATE `src/base/strbuf.c` | b01 | `make -C compiler` |
| b21 | code-1 | CREATE `src/base/codes.h` (`E_nnn = nnn` for every code of the `language.md` §15.2 table with its title as a comment, `DIAG_CODE_COUNT`, plus `#define E_399 399` for the provisional Q190 code outside `DIAG_CODE_COUNT`) | none | `make -C compiler` and `DIAG_CODE_COUNT` equals the number of distinct `E` codes in the §15.2 table (one `grep` pipeline, written in the task report) |
| b11 | test | CREATE `tests/unit/test_vec.c` | b01, b03 | `make -C compiler test` |
| b12 | test | CREATE `tests/unit/test_map.c` (insertion order, replace, delete then reinsert, growth to 100000, string and integer keys, collisions via a custom constant hash) | b04, b05, b03 | `make -C compiler test` |
| b13 | test | CREATE `tests/unit/test_hash.c` (SHA-256 vectors, chunked updates equal one update, `hash_bytes` stable values) | b05, b03 | `make -C compiler test` |
| b14 | test | CREATE `tests/unit/test_json.c` (`open_memstream`; same escape cases as `test_diag.c`) | b06, b03 | `make -C compiler test` |
| b15 | test | CREATE `tests/unit/test_lint.c` | b07, b03 | `make -C compiler test` |
| b16 | test | CREATE `tests/unit/test_diag_note.c` (notes order, fix, `DIAG_NONE` no-op, JSON and human forms, notes survive sort, ids after more adds) | b08, b09, b03 | `make -C compiler test` |
| b17 | test | CREATE `tests/unit/test_diag_lint.c` (every level, counts, JSON `"code":null`, human `[NAME]`, set after add does not change earlier diagnostics) | b08, b10, b07, b03 | `make -C compiler test` |
| b20 | test | CREATE `tests/unit/test_strbuf.c` (append mix, `sb_printf` growth past 4 KiB, embedded NUL via `sb_putn`, clear and reuse, free under ASan) | b19, b03 | `make -C compiler test` |
| b18 | review | none (read-only: `make -C compiler test` with `CC=gcc` and `CC=clang`, byte-for-byte JSON of old `test_diag`; `codes.h` against the §15.2 table) | b01..b17, b19, b20, b21 | `make -C compiler test` |

Widths: scaffold 3, code-1 9, test 8, review 1. 21 tasks. The existing `tests/unit/test_diag.c` must pass untouched (Requirement 16, 20).

### Stage M0c: `safec` driver, CLI test, architecture doc (C, sh). Pool: 4. Max width 7. Starts after M0a and M0b are merged.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| c01 | scaffold | EDIT `compiler/Makefile` (rule `$(B)/safec`, `all` builds it, `test-cli`, `test` includes it) | M0a, M0b | `make -C compiler -n all` lists `safec` |
| c02 | scaffold | CREATE `src/driver/version.h`, `options.h` (with the marked per-milestone sections and `OptRow`), `session.h`, `pipeline.h`, `cmds.h`, `inject.h` (declarations exactly as in Interfaces) | M0b | `make -C compiler` |
| c03 | code-1 | CREATE `src/driver/options.c` | c02 | `make -C compiler` |
| c04 | code-1 | CREATE `src/driver/session.c` | c02 | `make -C compiler` |
| c05 | code-1 | CREATE `src/driver/pipeline.c` | c02 | `make -C compiler` |
| c06 | code-1 | CREATE `src/driver/inject.c` | c02 | `make -C compiler` |
| c07 | code-1 | CREATE `src/driver/main.c` (parse options, `cmd_find`, call the command; nothing else) | c02 | `make -C compiler` |
| c14 | code-1 | CREATE `src/driver/cmds.c` (`cmd_table` rows `compile`, `check`, `build`, `link`, `test`; `cmd_find`, `cmd_unimplemented`, `cmd_pipeline`) | c02 | `make -C compiler` |
| c08 | code-1 | CREATE `compiler/docs/architecture.md` (pipeline from the parent plan, directory ownership, include rule D2, how to add stage, flag, lint, test area, decisions D1 to D6) | c01, c02 | `test -s compiler/docs/architecture.md` |
| c09 | test | CREATE `tests/unit/test_options.c` | c03 | `make -C compiler test` |
| c10 | test | CREATE `tests/unit/test_session.c` (temp file load, missing file, lint overrides applied, free under ASan) | c04 | `make -C compiler test` |
| c11 | test | CREATE `tests/unit/test_inject.c` | c06 | `make -C compiler test` |
| c12 | test | CREATE `tests/cli/run.sh` (builds its fixtures with `printf` in a temp dir; checks Requirements 21 to 23, every exit code, every command row incl. `build`/`link`/`test` exiting 2 and an unknown command) | c03..c07, c14 | `make -C compiler test-cli` |
| c13 | review | none (read-only: `make -C compiler test`, `sh compiler/ci.sh`, docs against behaviour) | c01..c12, c14 | `sh compiler/ci.sh` |

Widths: scaffold 2, code-1 7, test 4, review 1. 14 tasks. The `inject.c` task has a small, fixed grammar; `pipeline.c` is the only task that decides the output stream (D5).

### Totals

- 52 tasks in 3 stages (17 + 21 + 14); 4 batches per stage (5 in M0a, which has a one-task `code-2`) plus run-time fix batches.
- Maximum parallel width: 10 tasks (M0a `code-1`); with M0a and M0b side by side, up to 19 independent tasks exist at once, so a pool of 6 is the useful maximum. Recommended pool: M0a 5, M0b 6, M0c 4.
- **Critical path:** b02 (lint.h, `diag.h`) → b08 (`diag.c` edit) → b16/b17 (diag tests) → c02 (driver headers) → c05 (`pipeline.c`) → c12 (CLI test) → c13 (review): the 4 batches of M0b, then the 4 of M0c.

### Risks and mitigations

- `make -j` and the archive rules: `ar` rules `rm -f` the archive first and every object rule does `mkdir -p`; `ci.sh` builds one configuration with `-j4`.
- Sanitizer leak reports in tests that abort (trap tests run generated programs, not the compiler): `ASAN_OPTIONS=detect_leaks=1` applies to the compiler; run programs get their own sanitizer flags from M6.
- Shell portability: scripts are checked with `sh -n`, and the review task runs the self-test under both `dash` and `bash` where installed.
- `-fno-sanitize-recover=all` makes UBSan hits abort the test; that is intended.

## Open questions

These go to `compiler/docs/spec-issues.md` (task a11 writes them as SI-001 to SI-009). Each states the reading implemented.

1. **SI-001 JSON shapes of `notes` and `fix`.** modules-and-tooling.md §3 gives `"notes": [...]` and `"fix": null` only, and language.md §15.1 says "where possible, a suggested fix". Implemented: a note is `{"message","span"}`; a fix is one replacement `{"message","span","end","replacement"}`. A multi-edit fix is not representable.
2. **SI-002 JSON for lints.** §3 says a diagnostic has `"code": "E001"` but lints are "named warnings without codes". Implemented and confirmed by the user (2026-12-07): `"code":null` plus `"lint":"NAME"`.
3. **SI-003 Lint set and defaults.** Resolved by spec edit S17 (Q192, Q194): `modules-and-tooling.md` §3 now lists `implicit_drop` (`note`), `unused_scope_result` (`warn`), `unwaited_child` (`warn`) and `unreachable_code` (`warn`). M0 ships the first three; M5 adds the `unreachable_code` row to `LINT_LIST`.
4. **SI-004 Trap line format.** language.md §14.4 shows `cat.sc:41:20: trap: index out of bounds` (Q172) and, a few lines later, `cat.sc:41:20: trap: index 7 out of range for length 4` (Q160). Both are "for example". `trap_*` tests match the KIND as a prefix (`index`). The exact messages need one normative list. Also: "exit status of `abort` on the target" is taken as 134 under `sh` on Linux.
5. **SI-005 Severity of a `deny` lint and `--lint` syntax.** §3 gives the four levels and `--lint NAME=LEVEL`. Implemented: `deny` is severity error and affects the exit status; `allow` drops it; repeated `--lint` for one name: the last wins; `--lint=NAME=LEVEL` is not accepted.
6. **SI-006 Diagnostic output channel and exit codes.** The spec is silent. Implemented and confirmed by the user (2026-12-07): human form on stderr, NDJSON on stdout, exit 0, 1 (an error was reported), 2 (usage or I/O failure).
7. **SI-007 Long-form explanations.** §15.1: "Each code has a long-form explanation that the tool can print." No flag is named (`--explain Ennn` would be natural). Not in M0.
8. **SI-008 `--version` format** is not specified. Implemented `safec 0.1.0`.
9. **SI-009 Annex A numbering.** Rows Q14 to Q17 and Q159 are absent from the table: it has 200 `Q<n>` rows (Q1–Q205) plus `Q-P1`..`Q-P3`, 203 in all. `make qcheck` reads the set of rows present in the spec as the universe to cover. Named rows (`G.4.x`, `OI-n`, `TI`, `DYN`, ...) are not tracked by `qcheck`.

Plan-level, not spec issues:
- **CI provider.** `ci.sh` is the whole of "CI script" in M0. A hosted workflow (GitHub Actions) that calls it can be added when a remote exists; none is configured in the repo.
- **Runner modes `compile` and `run`** use provisional `safec` command lines until M6 (one file, `tests/lib/mode.sh`).
- **`intern.c` has its own hash table.** Left alone; moving it onto `map`/`hash` is possible but not needed for M1 to M3.
