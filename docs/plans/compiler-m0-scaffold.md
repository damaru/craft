# PRD: SafeC compiler M0, the rest of the scaffold: conformance runner, CI, docs, base containers, diagnostic notes/fixes/lints, and the `safec` driver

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
- No JSON reader (see Decision D4), no `Set`, no string builder, no arena-backed vector. Add on first real need.
- No macOS, Windows or CI-provider integration (a GitHub Actions file would only call `ci.sh`; see Open questions).
- No change to the behaviour of existing `arena`, `intern`, `srcmap` modules, and no refactor of `intern.c` onto the new `map`/`hash`.
- No new language semantics. Where the spec is silent the choice is recorded in `compiler/docs/spec-issues.md` (see Open questions).

## Requirements

Numbered, each checkable with one command. The headings say which stage delivers each group: M0a (build, runner, CI, docs), M0b (base), M0c (driver).

### Build, test targets, CI (M0a)

1. (parent Req 1) `make -C compiler` builds `build/libbase.a` from `src/base/*.c` and `build/libcomp.a` from every other `src/*/*.c` except `src/driver/main.c`, under `-std=c11 -Wall -Wextra -Wpedantic -Werror`, with GCC and with Clang. `CC`, `B` (build dir, default `build`), `OPT` (default `-O0`) and `SAN` (default `-fsanitize=address,undefined -fno-sanitize-recover=all`) can be overridden on the command line. An empty `libcomp.a` is not an error.
2. Header dependencies are tracked with `-MMD -MP`: after `touch src/base/diag.h`, `make -C compiler -n` lists the objects that include it, and nothing else. Later milestones add `.c` files and directories without editing the Makefile. The Makefile ends with `-include mk/*.mk`; a later milestone that needs an extra rule (another archive, a tool, a test target) adds its own fragment `mk/<area>.mk` and appends to the variables `TEST_TARGETS` and `ALL_TARGETS` there. **Only M0 edits `compiler/Makefile`.**
3. `make -C compiler test` runs `test-unit` (every `tests/unit/test_*.c`), `test-conf` (`sh tests/run.sh --selftest`, then `sh tests/run.sh`) and, from M0c, `test-cli`. It returns non-zero if any of them fails. `make -C compiler test-unit`, `test-conf`, `qcheck`, `qindex` exist as separate targets. (Parent M0 pass condition: an empty suite runs on Linux.)
4. `sh compiler/ci.sh` (POSIX sh) builds from clean in a private build dir per configuration and runs `make test` for each pair of {`gcc`, `clang`} × {sanitized debug (`OPT=-O0`, default `SAN`), optimised (`OPT=-O2 SAN=`)}. One of the four builds uses `make -j4` to catch missing dependencies between rules. A missing compiler is a failure unless `--only gcc` or `--only clang` is given. `ASAN_OPTIONS=detect_leaks=1` and `UBSAN_OPTIONS=halt_on_error=1` are exported. It also fails if any file under `src/` or `tests/` mentions `docs/plans` (project rule: code never references plan files). It exits non-zero on the first failing configuration and prints one `ok`/`FAIL` line per configuration.

### Conformance runner (M0a)

5. (parent Req 4) `sh tests/run.sh [-v] [-j N] [--root DIR] [--update] [--selftest] [AREA[/TEST]...]` runs conformance tests. An **area** is a direct subdirectory of the root (default `tests`) that contains at least one `ok_*`, `err_*` or `trap_*` entry; `unit`, `lib`, `runner` and `cli` are never areas. A test is a file `ok_NAME.sc`, `err_NAME.sc`, `trap_NAME.sc`, or a directory `ok_NAME/`, `err_NAME/`, `trap_NAME/` whose entry point is `main.sc` (multi-unit tests; the directory is passed as `-I`).
6. It prints one line per test, sorted by name: `PASS area/name`, `FAIL area/name: reason` or `SKIP area/name: reason`, then `conformance: P passed, F failed, S skipped`, and exits 0 iff F = 0. With no areas it prints `conformance: 0 passed, 0 failed, 0 skipped` and exits 0 without needing a `safec` binary. Output with `-j 4` is byte-identical to `-j 1`.
7. The runner reads directives from the leading `//` comment block of the test's entry file (`docs/testing.md` is the normative list, and the only one: later milestones add no directive): `expect`, `warn`, `run`, `args`, `stdin`, `exit`, `trap`, `timeout`, `flags`, `mode`, `dump`, `skip`, `xfail`, `requires`, `files`, `bindings`, `q`. Unknown keys (for example M1's informational `// grammar: 2.8`) are ignored. Semantics of each are checked by a fixture in `tests/runner/cases/` (Requirement 9). Later milestones add test areas (a `mode` file plus tests) and, through one designated task each, new modes in `tests/lib/mode.sh` (M6: `compile`, `run`; M7: `proof`, `judge`); `run.sh`, `one.sh`, `check.sh`, `hdr.awk` and `diags.awk` are not edited after M0.
8. Diagnostics are read only from the NDJSON that `safec --json` writes (modules-and-tooling.md §3). A test is matched on (severity, code or `lint:NAME`, file, line[, col]), with the Q153 column unit. The runner never parses human-form diagnostics. A mismatch in count, code, line or column is a `FAIL` that prints expected and actual.
9. `sh tests/run.sh --selftest` runs the runner over `tests/runner/cases/` with the stub `tests/runner/fake_safec`, and compares the result lines to each area's `expected.txt`. The fixtures include negative cases that must come out as `FAIL` (wrong line, missing diagnostic, extra error, wrong stdout, trap kind mismatch, golden mismatch) as well as positive ones, for every directive of Requirement 7.
10. `--update` rewrites the golden files of `// dump:` tests from the actual output. A `// skip: REASON` test is counted as skipped and never run.
11. (parent Testing strategy) `make qcheck` (`tests/qcheck.sh`) prints how many Annex A rows of `spec/language.md` have a test whose `// q:` header names them, how many are waived `n/a` in `tests/qrows.txt`, and the rows with no test, with the milestone they are due in. The row universe is read from the spec: 184 rows today, the 181 rows `Q<n>` (Q14–Q17 and Q159 have no row) plus `Q-P1`..`Q-P3`. The tag is always `// q: Qnnn` (one or more ids). It exits non-zero when a `// q:` header or a `qrows.txt` line names a row that is not in the spec, and, with `STRICT=1 DUE=Mk`, when a row due at or before milestone `Mk` has no test. `make qindex` prints the generated mapping `Qn: tests...`. It also prints, informationally, the `E` codes of the §15.2 table (108 today) with no `err_*` test. `qcheck.sh` reads optional extra waiver files `tests/qrows.d/*.txt` (same line format) so M10's per-group exemption files need no edit of `qrows.txt` or `qcheck.sh`.

### Docs (M0a, M0c)

12. `compiler/docs/` holds `architecture.md` (M0c), `testing.md` (the normative runner conventions, M0a), `spec-issues.md` with its entry format and the open questions of this plan (M0a), and placeholders `interface-format.md`, `sir.md`, `core-format.md` (M0a). Each placeholder states its owner milestone, what the spec already fixes with section references, and `Status: placeholder`.

### Base containers (M0b)

13. `vec.h` provides a header-only growable array: `VEC(T)`, `vec_push`, `vec_pop`, `vec_reserve`, `vec_clear`, `vec_free`, with growth by doubling through `xrealloc`. It compiles without warnings in C11 under `-Wpedantic` with GCC and Clang (no statement expressions, no `typeof`).
14. `map.h`/`map.c`: a hash map with a caller-supplied hash and equality, constructors for pointer/integer keys and NUL-terminated string keys, replace-on-put, delete, and **iteration in insertion order** (so output that depends on iteration, such as `.sci` text and diagnostics, is deterministic). Growth keeps entries valid across rehash.
15. `hash.h`/`hash.c`: `hash_bytes`, `hash_u64`, `hash_combine` and SHA-256 (`Sha256` init/update/final and `sha256_hex`) matching the FIPS 180-4 test vectors for `""`, `"abc"`, the 448-bit two-block message and one million `a` (modules-and-tooling.md §5 requires a SHA-256 hash for embed records).
16. `json.h`/`json.c`: `json_escape` and `json_str` write JSON strings with the escapes of compiler-base.md Requirement 8 and the invalid-UTF-8 rule already in `diag.c` (each invalid byte becomes `\ufffd`). `diag.c` calls it, and `tests/unit/test_diag.c` passes unchanged.
17. `lint.h`/`lint.c`: the lint table (`implicit_drop` default `note`; `unused_scope_result` and `unwaited_child` default `warn`), the levels `allow`, `note`, `warn`, `deny`, and parsing of `NAME=LEVEL`. An unknown name or level is reported by `lint_parse` returning false.
17a. `strbuf.h`/`strbuf.c`: a growable string builder `Sb` (`sb_init`, `sb_putc`, `sb_puts`, `sb_putn`, `sb_printf`, `sb_str` (NUL-terminated, valid until the next write), `sb_len`, `sb_clear`, `sb_free`) over `xrealloc`. Used by M2 (compile-time strings, `.sci` writing) and M6 (C emission).

### Diagnostics API (M0b)

18. `diag_add` returns a `DiagId`. `diag_note(d, id, at, fmt, ...)` attaches a note with its own position. `diag_fix(d, id, from, to, repl, msg)` attaches one machine-applicable replacement (`from == to` inserts). A `DIAG_NONE` id is accepted by both and does nothing. Ids stay valid until `diags_print`, which sorts.
19. `diag_lint(d, lint, at, fmt, ...)` emits by the level in force: `allow` drops it (returns `DIAG_NONE`), `note` gives severity note, `warn` severity warning, `deny` severity error. `diags_set_lint` sets a level, `diags_lint_level` reads it. `diags_count(d, SEV_ERROR)` counts denied lints.
20. Output. Human form (existing line unchanged for coded diagnostics): attached notes follow as `  PATH:L:C: note: MSG`, a fix as `  PATH:L:C: fix: MSG (replace L:C..L2:C2 with "TEXT")`, a lint as `PATH:L:C: warning: [NAME]: MSG`. JSON form: a diagnostic without notes, fix or lint prints byte for byte what it prints now. With notes: `"notes":[{"message":"...","span":{"file":"...","line":L,"col":C}}]`. With a fix: `"fix":{"message":"...","span":{...},"end":{"line":L,"col":C},"replacement":"..."}`. A lint has `"code":null,"lint":"NAME"` in place of the code string.

### Driver (M0c)

21. `safec --version` prints one line `safec 0.1.0` and exits 0. `safec --help` prints usage and exits 0. `safec --list-lints` prints one `NAME LEVEL` line per lint with the level after `--lint` overrides.
22. `safec [--json] [--lint NAME=LEVEL]... [compile] FILE.sc...` loads each file into the `SrcMap` (a file that cannot be read gives `safec: error: cannot read PATH: REASON` on stderr and exit 2), runs the stage table (empty in M0), prints the diagnostics sorted (human form on stderr, NDJSON on stdout with `--json`) and exits 0 with no error, 1 with at least one error (including a denied lint), 2 for a usage or I/O failure. An unknown flag, an unknown lint name or level, or no input file is a usage failure.
23. `--inject-diag SEV:CODE:OFFSET:MESSAGE` (repeatable; `SEV` = `error`|`warning`|`note`; `CODE` = number or `Ennn`; for lints `lint:NAME:OFFSET:MESSAGE`) adds a diagnostic at a byte offset of the first input file. It exists so the CLI, the runner and later pipeline-level tests can produce real diagnostics before the front end exists. The message may contain `:`.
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

**D2. Include and library layout.** Base headers are included by bare name (`#include "arena.h"`, as today). Headers of other directories are included as `"sema/hir.h"`. The compile flags are `-Isrc -Isrc/base`. `libbase.a` holds `src/base/*.c`; `libcomp.a` holds the rest of `src/*/*.c` except `src/driver/main.c`; `build/safec` = `main.o` + `libcomp.a` + `libbase.a`. Unit tests link `libcomp.a libbase.a`. One archive for all non-base code keeps the Makefile free of per-directory rules; the directories are a source-organisation rule, not a link-time layering (no cyclic-dependency enforcement is promised).

**D3. Runner implementation: POSIX sh plus awk.** Same as the prototype's runners, no new dependency (jq is not assumed). NDJSON lines are produced by our own writer with a fixed key order and escaped quotes, so a small awk script reads the top-level object (`code`, `lint`, `severity`, the first `span`) reliably, and ignores the nested notes and fix. Scripts avoid bashisms (`local`, `[[ ]]`, arrays) so they run under `dash`.

**D4. The Q-row index is derived, not hand-edited.** The Testing strategy says `tests/qrows.txt` maps each row to its tests. A tracked file listing every test per row would be edited by every worker that adds a test, so parallel `/execute` tasks would conflict on it at every barrier. The source of truth is the `// q: Q12 Q40` header in each test; `make qindex` prints the mapping. `tests/qrows.txt` is a small tracked file of what cannot be derived: `Qn n/a REASON` for rows with no observable effect, `Qn due Mk` for the milestone expected to cover the row (default `M10`). `make qcheck` cross-checks both. This deviates from the parent's wording but keeps its purpose; flagged in the return note.

**D5. Diagnostics channel and exit codes.** The spec fixes neither. Choice: human diagnostics on stderr; `--json` writes NDJSON to stdout (a machine channel that does not mix with stderr noise, like `cargo --message-format=json`); exit 0/1/2 as in Requirement 22 (the prototype used 0/1). One function in `pipeline.c` selects the stream, so changing the decision is a one-line edit. Logged as spec issue SI-006.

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

`parse` and `check` flag spellings are the prototype's and are provided by M1 and M2. `compile` and `run` are provisional: M6 fixes the real command lines in `mode.sh`, and sanitizer flags reach the C compiler through `SAFEC_CFLAGS` (documented in `testing.md`). The driver side is split: M8f defines `--cc-flag` and the `SAFEC_CFLAGS` variable (it owns the floating-point flag policy and E409); M6 passes the resulting flags to the C compiler. `// dump: KIND` runs `safec --dump-KIND FILE` (no `--json`) and compares stdout to `NAME.KIND` next to the test (parent Testing strategy: `--dump-ast`, `--dump-hir`, `--dump-sir`).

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

The summary line counts XFAIL separately: `conformance: P passed, F failed, S skipped, X xfail`.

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
    const char *cmd;                         /* "compile" "build" "link" "test" or NULL */
    const char **files; size_t nfiles;
    const char **inject; size_t ninject;     /* --inject-diag specs */
    bool json, help, version, list_lints;
    bool lint_set[LINT_COUNT]; LintLevel lint[LINT_COUNT];
} Options;
int options_parse(Options *o, int argc, char **argv, FILE *err);   /* 0 ok; 2 usage error, message already on err */
void options_usage(FILE *out);
void options_free(Options *o);
```
Flags live in one table in `options.c` (`name`, takes-argument, handler), so M1 and later add rows (`--parse-only`, `--dump-ast`, `--target`, ...) without touching the parsing loop.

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
- Stub `fake_safec` (self-test only) reads the source named on its command line and acts on lines `// fake-diag: <one NDJSON line>`, `// fake-exit: N`, `// fake-dump: TEXT`, `// fake-prog-out: TEXT`, `// fake-prog-err: TEXT`, `// fake-prog-exit: N`; in `build` mode it writes `PROG` as a shell script that prints those. Each self-test area has an `expected.txt` with the exact result lines the runner must print for it.

### Consumed from earlier milestones

Nothing. M0 is the first milestone. Existing `base/` headers are consumed as listed in the brief.

### Provided to later milestones (so they can plan against it)

- M1: `Stage` table in `pipeline.c`; flag table in `options.c`; `tests/run.sh` with modes `parse`/`check` and `// dump: ast`; `vec.h` for token and node lists; `diag_note`/`diag_fix` for parse diagnostics. M1 creates `tests/grammar/` with `mode` = `parse`.
- M2: `map.h` (scopes, module tables), `hash.h` (SHA-256 for source, interface and embed hashes), `strbuf.h`; `main.c`/`options.c` extended with `--target` and `-I` rows (the ownership map lists `src/driver/main.c` under M2 as "first CLI"; this plan creates the minimal version, M2 extends it).
- M3 and later: `diag_lint`, the lint table (M5 adds `--explain-drops`, raises `implicit_drop` and owns the `unreachable_code` row); `make qcheck` with `STRICT=1 DUE=Mk` as a milestone exit gate.

**Driver map (who adds what to `src/driver/`).** M0c creates `main.c`, `options.c` (flag table), `pipeline.c` (Stage table), `session.c`/`session.h`, `inject.c`, `version.h`. Later milestones never rewrite these files: they add rows to the flag and Stage tables, each in one designated task of their own scaffold batch, and put their code in their own files. M2 owns `cmds.h` (the command dispatch: `compile`, `check`) with `cmd_check.c`, `cmd_compile.c`; M6 adds `cmd_build.c`, `cmd_link.c` and the target and C-compiler files (`target.h`, `ccdrv.h`, ...) and registers `build`/`link` in `cmds.h`; M7 hooks proofs through M6's `unit_pipe.c`; M8 adds `ccid.h`, `fpflags.h`, `bindtab.h`, `ldmsg.h` and its flag rows (`--cc-flag`, `--thread-binding`, `--os-binding`, `--gc-binding`, `--math-binding`).

**Makefile rule.** Only M0 edits `compiler/Makefile`. Later milestones add `mk/<area>.mk` fragments (Requirement 2).

**Runner rule.** Later milestones add test areas (`mode` file plus tests), new modes through one designated task editing `tests/lib/mode.sh`, waivers in `tests/qrows.d/<milestone>.txt`, and nothing else in `tests/run.sh`, `tests/lib/` or `tests/qcheck.sh` (Requirement 7).

### Assumed from MK

None. Two things later plans must reconcile: (a) M6 fixes `mode.sh` for `compile` and `run`, M7 adds `proof` and `judge`; (b) milestone plans that say they add a test directory add only `mode` plus test files, and put Q-row waivers in their own `tests/qrows.d/<milestone>.txt` in a single designated task.

## Execution plan

Three stages. **M0a and M0b run at the same time**: they share no file (M0a: Makefile, `tests/*` except `tests/unit`, `ci.sh`, `docs/`; M0b: `src/base/`, `tests/unit/`). M0c starts after both are merged, because the driver uses `lint.h`/`diag.h`/`json.h` (M0b) and the Makefile structure and `ci.sh` (M0a). Each stage ends with `make -C compiler test` green. M0b's unit tests use `make -C compiler test`, which works against both the old and the new Makefile.

Rules: no two tasks of a batch touch one file; only `[scaffold]` tasks edit the Makefile or shared headers; `docs/spec-issues.md` is edited only by task a11 here and, in later milestones, by one designated task per stage.

### Stage M0a: build system, runner, CI, docs (shell, make, markdown). Pool: 5. Max width 10.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| a01 | scaffold | EDIT `compiler/Makefile` (B/OPT/SAN/CC vars, `-Isrc -Isrc/base`, `-MMD -MP`, `libbase.a`, `libcomp.a`, unit rule to `$(B)/unit/`, targets `test`, `test-unit`, `test-conf`, `qcheck`, `qindex`, `clean`, exported ASan/UBSan options, `TEST_TARGETS`/`ALL_TARGETS` and a final `-include mk/*.mk`); CREATE `compiler/mk/README` (fragment rules) | none | `make -C compiler clean all test-unit` |
| a02 | scaffold | CREATE `compiler/docs/testing.md` (normative directives incl. `xfail`, `requires`, `files`, `bindings`, `timeout`; modes and who adds them; test kinds; script contracts, env vars; self-test stub format; qrows and `qrows.d/` format; how to add an area) | none | `test -s compiler/docs/testing.md` |
| a03 | code-1 | CREATE `compiler/tests/lib/hdr.awk` | a02 | `printf '// expect: E001 line 3\n// q: Q1\nx\n// no\n' \| awk -f compiler/tests/lib/hdr.awk` prints two TSV lines |
| a04 | code-1 | CREATE `compiler/tests/lib/diags.awk` | a02 | feed one NDJSON line with a note and a fix; prints one TSV line (checked by hand in the task) |
| a05 | code-1 | CREATE `compiler/tests/lib/mode.sh` | a02 | `sh -n compiler/tests/lib/mode.sh` |
| a06 | code-1 | CREATE `compiler/tests/lib/check.sh` | a02 | `sh -n compiler/tests/lib/check.sh` |
| a07 | code-1 | CREATE `compiler/tests/lib/one.sh` | a02 | `sh -n compiler/tests/lib/one.sh` |
| a08 | code-1 | CREATE `compiler/tests/run.sh` | a02 | `sh compiler/tests/run.sh` prints `conformance: 0 passed, 0 failed, 0 skipped` and exits 0 |
| a09 | code-1 | CREATE `compiler/tests/qcheck.sh`, `compiler/tests/qrows.txt`, `compiler/tests/qrows.d/.keep` | a02 | `sh compiler/tests/qcheck.sh` exits 0 and reports 184 rows, 0 covered |
| a10 | code-1 | CREATE `compiler/ci.sh` | a01, a02 | `sh -n compiler/ci.sh` |
| a11 | code-1 | CREATE `compiler/docs/spec-issues.md` (entry format; SI-001..SI-009 from Open questions below) | none | `test -s compiler/docs/spec-issues.md` |
| a12 | code-1 | CREATE `compiler/docs/interface-format.md`, `compiler/docs/sir.md`, `compiler/docs/core-format.md` (placeholders with owner milestone and spec facts: modules-and-tooling.md §5 interface contents, parent "Key data structures", rules.md §D.3) | none | `test -s` on each of the three |
| a13 | test | CREATE `compiler/tests/runner/fake_safec` | a03..a08 | `sh -n compiler/tests/runner/fake_safec` |
| a14 | test | CREATE `compiler/tests/runner/cases/ok/*`, `.../err/*` and each area's `mode` and `expected.txt` (ok with warn/note, multi-expect, col, file; err wrong line, missing, extra) | a13 | `sh compiler/tests/run.sh --selftest ok err` |
| a15 | test | CREATE `compiler/tests/runner/cases/trap/*`, `.../run/*` (args, stdin, exit, run lines, skip, timeout, xfail/xpass, requires, files, bindings) with `mode` and `expected.txt` | a13 | `sh compiler/tests/run.sh --selftest trap run` |
| a16 | test | CREATE `compiler/tests/runner/cases/multi/*` (directory tests with `main.sc`), `.../golden/*` (dump, `--update`), `.../lint/*` (`lint:NAME` expectations) with `mode` and `expected.txt` | a13 | `sh compiler/tests/run.sh --selftest multi golden lint` |
| a17 | review | none (read-only: scripts under dash and bash, docs against behaviour, `make -C compiler test`, `sh compiler/ci.sh --only gcc`) | a01..a16 | `make -C compiler test` |

Widths: scaffold 2, code-1 10, test 4, review 1. 17 tasks.

### Stage M0b: base containers, lint table, diagnostic notes, fixes and lints (C). Pool: 6. Max width 8.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| b01 | scaffold | CREATE `src/base/vec.h` (complete), `src/base/map.h`, `src/base/hash.h`, `src/base/json.h`, `src/base/strbuf.h` | none | `make -C compiler` |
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
| b11 | test | CREATE `tests/unit/test_vec.c` | b01, b03 | `make -C compiler test` |
| b12 | test | CREATE `tests/unit/test_map.c` (insertion order, replace, delete then reinsert, growth to 100000, string and integer keys, collisions via a custom constant hash) | b04, b05, b03 | `make -C compiler test` |
| b13 | test | CREATE `tests/unit/test_hash.c` (SHA-256 vectors, chunked updates equal one update, `hash_bytes` stable values) | b05, b03 | `make -C compiler test` |
| b14 | test | CREATE `tests/unit/test_json.c` (`open_memstream`; same escape cases as `test_diag.c`) | b06, b03 | `make -C compiler test` |
| b15 | test | CREATE `tests/unit/test_lint.c` | b07, b03 | `make -C compiler test` |
| b16 | test | CREATE `tests/unit/test_diag_note.c` (notes order, fix, `DIAG_NONE` no-op, JSON and human forms, notes survive sort, ids after more adds) | b08, b09, b03 | `make -C compiler test` |
| b17 | test | CREATE `tests/unit/test_diag_lint.c` (every level, counts, JSON `"code":null`, human `[NAME]`, set after add does not change earlier diagnostics) | b08, b10, b07, b03 | `make -C compiler test` |
| b20 | test | CREATE `tests/unit/test_strbuf.c` (append mix, `sb_printf` growth past 4 KiB, embedded NUL via `sb_putn`, clear and reuse, free under ASan) | b19, b03 | `make -C compiler test` |
| b18 | review | none (read-only: `make -C compiler test` with `CC=gcc` and `CC=clang`, byte-for-byte JSON of old `test_diag`) | b01..b17, b19, b20 | `make -C compiler test` |

Widths: scaffold 3, code-1 8, test 8, review 1. 20 tasks. The existing `tests/unit/test_diag.c` must pass untouched (Requirement 16, 20).

### Stage M0c: `safec` driver, CLI test, architecture doc (C, sh). Pool: 4. Max width 6. Starts after M0a and M0b are merged.

| id | batch | files | depends on | done when |
|---|---|---|---|---|
| c01 | scaffold | EDIT `compiler/Makefile` (rule `$(B)/safec`, `all` builds it, `test-cli`, `test` includes it) | M0a, M0b | `make -C compiler -n all` lists `safec` |
| c02 | scaffold | CREATE `src/driver/version.h`, `options.h`, `session.h`, `pipeline.h`, `inject.h` (declarations exactly as in Interfaces) | M0b | `make -C compiler` |
| c03 | code-1 | CREATE `src/driver/options.c` | c02 | `make -C compiler` |
| c04 | code-1 | CREATE `src/driver/session.c` | c02 | `make -C compiler` |
| c05 | code-1 | CREATE `src/driver/pipeline.c` | c02 | `make -C compiler` |
| c06 | code-1 | CREATE `src/driver/inject.c` | c02 | `make -C compiler` |
| c07 | code-1 | CREATE `src/driver/main.c` | c02 | `make -C compiler` |
| c08 | code-1 | CREATE `compiler/docs/architecture.md` (pipeline from the parent plan, directory ownership, include rule D2, how to add stage, flag, lint, test area, decisions D1 to D6) | c01, c02 | `test -s compiler/docs/architecture.md` |
| c09 | test | CREATE `tests/unit/test_options.c` | c03 | `make -C compiler test` |
| c10 | test | CREATE `tests/unit/test_session.c` (temp file load, missing file, lint overrides applied, free under ASan) | c04 | `make -C compiler test` |
| c11 | test | CREATE `tests/unit/test_inject.c` | c06 | `make -C compiler test` |
| c12 | test | CREATE `tests/cli/run.sh` (builds its fixtures with `printf` in a temp dir; checks Requirements 21 to 23, every exit code) | c03..c07 | `make -C compiler test-cli` |
| c13 | review | none (read-only: `make -C compiler test`, `sh compiler/ci.sh`, docs against behaviour) | c01..c12 | `sh compiler/ci.sh` |

Widths: scaffold 2, code-1 6, test 4, review 1. 13 tasks. The `inject.c` task has a small, fixed grammar; `pipeline.c` is the only task that decides the output stream (D5).

### Totals

- 50 tasks in 3 stages (17 + 20 + 13), 4 batches per stage plus run-time fix batches.
- Maximum parallel width: 10 tasks (M0a `code-1`); with M0a and M0b side by side, up to 18 independent tasks exist at once, so a pool of 6 is the useful maximum. Recommended pool: M0a 5, M0b 6, M0c 4.
- **Critical path:** b02 (lint.h, `diag.h`) → b08 (`diag.c` edit) → b16/b17 (diag tests) → c02 (driver headers) → c05 (`pipeline.c`) → c12 (CLI test) → c13 (review): the 4 batches of M0b, then the 4 of M0c.

### Risks and mitigations

- `make -j` and the archive rules: `ar` rules `rm -f` the archive first and every object rule does `mkdir -p`; `ci.sh` builds one configuration with `-j4`.
- Sanitizer leak reports in tests that abort (trap tests run generated programs, not the compiler): `ASAN_OPTIONS=detect_leaks=1` applies to the compiler; run programs get their own sanitizer flags from M6.
- Shell portability: scripts are checked with `sh -n`, and the review task runs the self-test under both `dash` and `bash` where installed.
- `-fno-sanitize-recover=all` makes UBSan hits abort the test; that is intended.

## Open questions

These go to `compiler/docs/spec-issues.md` (task a11 writes them as SI-001 to SI-009). Each states the reading implemented.

1. **SI-001 JSON shapes of `notes` and `fix`.** modules-and-tooling.md §3 gives `"notes": [...]` and `"fix": null` only, and language.md §15.1 says "where possible, a suggested fix". Implemented: a note is `{"message","span"}`; a fix is one replacement `{"message","span","end","replacement"}`. A multi-edit fix is not representable.
2. **SI-002 JSON for lints.** §3 says a diagnostic has `"code": "E001"` but lints are "named warnings without codes". Implemented: `"code":null` plus `"lint":"NAME"`.
3. **SI-003 Lint set and defaults.** §3 lists only `implicit_drop` (default `note`). `unused_scope_result` (concurrency.md, "Value of a `scope`", "is a warning") and `unwaited_child` (lib/process.md L-process-1, no level stated) are named elsewhere. Language.md §8.2 also calls unreachable code "a warning" with neither a code nor a lint name, and E303 is a warning with a code. Implemented defaults: `warn` for both added lints; no lint for unreachable code. §3 should list every lint.
4. **SI-004 Trap line format.** language.md §14.4 shows `cat.sc:41:20: trap: index out of bounds` (Q172) and, a few lines later, `cat.sc:41:20: trap: index 7 out of range for length 4` (Q160). Both are "for example". `trap_*` tests match the KIND as a prefix (`index`). The exact messages need one normative list. Also: "exit status of `abort` on the target" is taken as 134 under `sh` on Linux.
5. **SI-005 Severity of a `deny` lint and `--lint` syntax.** §3 gives the four levels and `--lint NAME=LEVEL`. Implemented: `deny` is severity error and affects the exit status; `allow` drops it; repeated `--lint` for one name: the last wins; `--lint=NAME=LEVEL` is not accepted.
6. **SI-006 Diagnostic output channel and exit codes.** The spec is silent. Implemented: human form on stderr, NDJSON on stdout, exit 0, 1 (an error was reported), 2 (usage or I/O failure).
7. **SI-007 Long-form explanations.** §15.1: "Each code has a long-form explanation that the tool can print." No flag is named (`--explain Ennn` would be natural). Not in M0.
8. **SI-008 `--version` format** is not specified. Implemented `safec 0.1.0`.
9. **SI-009 Annex A numbering.** Rows Q14 to Q17 and Q159 are absent from the table: it has 181 `Q<n>` rows plus `Q-P1`..`Q-P3`, 184 in all, not 186. `make qcheck` treats the set of rows present as the set to cover. Named rows (`G.4.x`, `OI-n`, `TI`, `DYN`, ...) are not tracked by `qcheck`.

Plan-level, not spec issues:
- **CI provider.** `ci.sh` is the whole of "CI script" in M0. A hosted workflow (GitHub Actions) that calls it can be added when a remote exists; none is configured in the repo.
- **Runner modes `compile` and `run`** use provisional `safec` command lines until M6 (one file, `tests/lib/mode.sh`).
- **`intern.c` has its own hash table.** Left alone; moving it onto `map`/`hash` is possible but not needed for M1 to M3.
