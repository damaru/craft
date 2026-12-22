# Conformance runner conventions

This document is normative. It defines how every conformance test of the Craft
compiler is laid out, invoked, judged and traced back to the spec. Tasks a03
through a09 implement the runner from these rules; every rule here is stated
precisely so the scripts can be built without re-deciding anything. Spec
references are by file and section (`spec/modules-and-tooling.md` §3,
`spec/language.md` §14.4, §15.2); the Q-row identifiers referenced as `Qn`
live in `tests/qrows.universe` for test traceability.

## 1. Overview

There is one driver, `tests/run.sh`, for every conformance test of every
milestone. A milestone adds an area directory and tests to it, and nothing
else. The runner, its libraries and its self-test are fixed after M0; later
milestones extend only the test tree (`tests/<area>/...`), the mode table in
`tests/lib/mode.sh` at their one designated task, and the Q-row due map
(§14). A conformance test is any `ok_*`/`g_*`, `err_*` or `trap_*` entry in
an area (§3), judged against `craft --json` output only (§5).

The runner is driven from the Makefile: `make test-conf` runs the self-test
(§12) and then the full suite.

## 2. Invocation

```
sh tests/run.sh [-v] [-j N] [--root DIR] [--update] [--selftest] [AREA[/TEST]...]
```

- `-v` — verbose. After each failing test's result line, print the test's
  captured output (craft stdout/stderr and program stdout/stderr). Captured
  output is buffered per test exactly like result lines, so `-v` output keeps
  the same order as the result lines and parallel runs stay deterministic.
- `-j N` — run up to `N` tests in parallel. The output with
  `-j 4` must be byte-identical to `-j 1`: each test's lines are buffered
  until the test finishes and are then printed in sorted order (§4).
- `--root DIR` — the test root, the directory whose subdirectories are the
  areas (§3). Default: `tests` (relative to the compiler root).
- `--update` — golden mode (§13): a `// dump: KIND` test rewrites its golden
  file `NAME.KIND` from the actual output instead of comparing. Tests without
  a `// dump:` directive are unaffected.
- `--selftest` — run the runner over `tests/runner/cases/` with the stub
  compiler `tests/runner/fake_craft` and compare result lines to each area's
  `expected.txt` (§12). No real `craft` is needed or used.
- `AREA[/TEST]...` — positional selectors. An argument `area` runs every test
  in that area; `area/test` runs that one test, where `test` is the test's
  base name (`ok_foo`, not `ok_foo.craft`). With no positional arguments, every
  area in the root runs. Selectors run tests they name even if the area also
  holds non-area entries; an argument naming a reserved name (§3) or a
  nonexistent area/test is an error.

## 3. Areas and tests

An **area** is a direct subdirectory of the root (default `tests`) that
contains at least one `ok_*`/`g_*`, `err_*` or `trap_*` entry. A subdirectory with
no such entries is not an area and is ignored entirely (no result lines, no
error). The names `unit`, `lib`, `runner` and `cli` are never areas, even if
they contain `ok_*` entries: `tests/unit/` holds C unit tests, `tests/lib/`
holds the runner libraries, `tests/runner/` holds the self-test (§12), and
`tests/cli/` holds end-to-end CLI tests; none of them is a conformance area.

A **test** is one of:

- `ok_NAME.craft` (or `g_NAME.craft`), `err_NAME.craft` or `trap_NAME.craft` — a single
  source file; `g_` is an alias of `ok_` used by the M2/M3 plan rows;
- a directory `ok_NAME/` (or `g_NAME/`), `err_NAME/` or `trap_NAME/` whose
  entry point is `main.craft` — a multi-unit test. The directory is passed to
  craft as `-I`, so the units may `use` each other by bare name.

The **test directory** of a file test is the directory containing the file;
of a directory test, the directory itself. `// files:` paths (§7) always
resolve relative to the test directory.

The area's mode (§9) is the one-word file `tests/<area>/mode`, default
`check` when absent.

## 4. Result lines and summary

The runner prints exactly one result line per test, sorted lexicographically
by `area/name`:

```
PASS area/name
FAIL area/name: reason
SKIP area/name: reason
XFAIL area/name: reason
XPASS area/name
```

- `PASS` — the test met every check of its kind (§6) in its mode (§9).
- `FAIL` — a check failed; `reason` says which (missing diagnostic, extra
  error, wrong line, wrong stdout, trap kind mismatch, golden mismatch,
  timeout, ...). A `FAIL` under `// xfail:` becomes `XFAIL` with that reason.
- `SKIP` — the test was not run, because of `// skip:` or an unmet
  `// requires:`; `reason` is the directive's text.
- `XFAIL` — a `FAIL` that the test declared with `// xfail:`. Not a failure.
- `XPASS` — a `PASS` that the test declared with `// xfail:`. This counts as
  a failure (the declared failure did not happen; the test is stale).

The `lib/one.sh` worker (§11) reports the raw `PASS`, `FAIL` or `SKIP` of a
test; the `XFAIL`/`XPASS` conversion is done by `run.sh` from the parsed
`// xfail:` directive.

After all result lines, the runner always prints the summary line:

```
conformance: P passed, F failed, S skipped, X xfail
```

`F` includes every `XPASS`. `XFAIL` tests count in `X` only. The exit status
is 0 if and only if `F = 0`.

With no areas in the root, the runner prints only
`conformance: 0 passed, 0 failed, 0 skipped, 0 xfail` and exits 0; no `craft`
binary is needed for that run.

## 5. Diagnostic matching

The runner reads **only** the NDJSON that `craft --json` writes to stdout, in
the record shape fixed by `spec/modules-and-tooling.md` §3. It never parses
the human-form diagnostics, and it never treats non-empty stderr as a failure
by itself (§10).

A diagnostic in a test is matched on the tuple

```
(severity, code or lint:NAME, file, line[, col])
```

- `severity` is `error` or `warning` as emitted (§3 of
  `spec/modules-and-tooling.md`; a `deny` lint has severity `error`).
- The id is the `E` code, or `lint:NAME` for a lint (a record with
  `"code": null` and `"lint": "NAME"`).
- `file`, `line`, `col` are the record's `span` values. `line` is 1-based;
  `col` is the Q153 unit — the 1-based UTF-8 byte offset within the line, a
  tab counting as one byte, `\r` before `\n` part of the line terminator
  (`spec/language.md` §15.1, `spec/modules-and-tooling.md` §3).
- A directive may omit `col` and `file` (§7); then those components are not
  compared. `file` defaults to the test's entry source.

A mismatch of count, code, line or column is a `FAIL` whose reason prints
expected vs actual for the offending diagnostic. Nested notes and fix objects
inside a record are ignored by the matcher (`lib/diags.awk`, §11); notes
themselves are checked only when a test lists them with `// note:` (§6).

## 6. Test kinds

The `ok_`/`g_`, `err_` and `trap_` prefixes fix the judgment (`g_` is the
`ok_` alias introduced for the M2/M3 plan rows):

- **`ok_NAME`** — craft exits 0. There must be no `error`-severity
  diagnostic, and no `warning`-severity diagnostic other than those listed
  with `// warn:` (the actual warnings must equal the `// warn:` lines as a
  multiset). Notes are checked only when the test lists `// note:` lines,
  and then they must equal those lines. Then the mode's own checks apply
  (§9): for `run`-like modes, the exit status, stdout and stdin checks.
- **`err_NAME`** — craft exits 1. The multiset of `error`-severity
  diagnostics must equal the `// expect:` lines exactly: same count, same
  ids, same files, same lines (and columns where given). Warnings and notes
  are ignored unless the test lists them with `// warn:` / `// note:`.
  Several `// expect:` lines make a multi-error test; one `// expect:` line
  is a single-error test. An `err_` test with no `// expect:` line can only
  pass if craft reports no errors, which contradicts exit 1, so it always
  fails — the runner reports the reason.
- **`trap_NAME`** — the build is clean (craft exits 0 with no error or
  warning diagnostic), the program is built and run, and it ends with status
  134 (SIGABRT as seen by `sh`, the exit status of `abort` on the target,
  `spec/language.md` §14.4). Its first stderr line must match

  ```
  FILE:LINE:COL: trap: KIND...
  ```

  where `FILE` is the test's entry source, `LINE` and `COL` are the
  1-based position of the failing check (any positive integers), and `KIND`
  is matched as a **prefix** against the value of the `// trap:` directive
  (`spec/language.md` §14.4, Q172; SI-004 — the spec's example messages
  differ, so only the kind prefix is normative). Trap tests execute like
  `run`-mode tests; `// trap:` applies in run-like modes (§7).

A per-test time limit of `TIMEOUT` seconds (default 20) is enforced with
`timeout(1)` around the whole test; expiry is

```
FAIL area/name: timeout
```

A per-test `// timeout: N` directive overrides the limit (§7).

## 7. Directives

Directives are comments in the test's entry file header (§8). The full
syntax:

```
// expect: E105 line 7                      error, code at line (repeatable)
// expect: E001 line 3 col 5 file util.craft   optional col and file (default file: the test entry)
// expect: lint:implicit_drop line 9        denied lint
// warn: E303 line 4                        warning (or `note:` for a note), code or lint:NAME
// note: E303 line 4                        expected note (same id/line/col/file form as warn:)
// run: hello                               one expected stdout line (repeatable; bare `// run:` = empty line)
// args: a b      // stdin: line (repeatable)     // exit: 3
// trap: index                              (trap_ tests)
// flags: --lint implicit_drop=warn         extra craft flags
// mode: check                              override the area mode
// dump: ast                                golden compare with NAME.ast
// skip: reason                             not run, counted as skipped
// xfail: reason                            a FAIL is XFAIL (not a failure); a PASS is XPASS (a failure)
// requires: std/vec std/io                 SKIP with that reason while a listed std unit is missing
// files: data.txt in/b.txt                 copied from the test directory into the run directory first
// bindings: single posix                   run once per value with --thread-binding=VALUE; each run is a result line
// timeout: 60                              per-test limit in seconds (default TIMEOUT)
// q: Q12 Q40                               Q-row ids this test covers
```

Semantics, precisely:

- `// expect:` is repeatable; each line is one expected error-severity
  diagnostic. `line` is required; `col` and `file` are optional. The default
  file is the test's entry source. The id is an `E` code or `lint:NAME`.
- `// warn:` (and `// note:`) take the same id/line/col/file form for one
  expected warning (note). `// warn:` is repeatable.
- `// run:` is repeatable; each line is one expected stdout line, compared
  exactly — a bare `// run:` (empty value) means one expected empty line.
  The actual stdout must equal the listed lines, in order, exactly.
- `// args:` gives the argument list passed to the program (word-split on
  whitespace, no quoting).
- `// stdin:` is repeatable; each line is one input line fed to the program's
  stdin, in order.
- `// exit:` is the expected program exit status; default 0.
- `// trap:` gives the expected trap kind for a `trap_` test (§6); it is
  matched as a prefix of the reported kind.
- `// flags:` adds extra flags to the craft invocation (split on
  whitespace), after the mode's own flags.
- `// mode:` overrides the area's mode for this test (§9).
- `// dump:` names a golden dump kind (§13).
- `// skip:` keeps the test from running; it is counted as skipped with the
  directive's text as the reason.
- `// xfail:` declares that a `FAIL` is expected (`XFAIL`, not a failure)
  and a `PASS` is stale (`XPASS`, a failure). The reason text is reported
  with `XFAIL`.
- `// requires:` lists std units (e.g. `std/vec std/io`); while any listed
  unit is missing from the stdlib, the test is `SKIP`ped with that reason.
- `// files:` lists paths copied from the test directory into the run
  directory before the test runs (subdirectory paths are kept).
- `// bindings:` lists one or more thread-binding values. The test runs once
  per value, each run passing `--thread-binding=VALUE` to craft; each run
  produces its own result line. A run's line is named `area/name@VALUE`, so
  the sorted-output rule of §4 still holds.
- `// timeout:` overrides `TIMEOUT` for this test, in seconds.
- `// q:` lists one or more Q-row ids (`Q12 Q40`) this test covers (§14).

`// trap:`, `// exit:` and `// run:` apply in run-like modes — modes that
build and then execute the program (today: `run`; any mode added later that
executes the program honours them the same way). In `parse`, `check` and
`compile` modes these directives are ignored.

## 8. Directive reader rules

Directives are read from the **leading `//` comment block** of the test's
entry file (`lib/hdr.awk`, §11):

- Reading stops at the first line that does not start with `//`.
- The format is `// KEY: VALUE`: the value is everything after `KEY:` with
  leading and trailing whitespace trimmed; the value may be empty (a bare
  `// run:`).
- The reader prints one `KEY<TAB>VALUE` line per directive; repeated keys are
  repeated lines.
- Unknown keys are ignored by the runner.
- `make qcheck` (§14) warns about a key that is neither a runner directive,
  nor a key declared by a mode (§9), nor an informational key — so a typo
  such as `// opts:` for `// flags:` is caught.
- Informational keys (e.g. `// grammar: 2.8`, noting which grammar rule a
  test exercises) are declared in this document where they are introduced and
  are ignored by the runner and by `qcheck` alike.

## 9. Modes

The mode fixes the craft command line and what `ok_` means. An area's mode is
the one-word file `tests/<area>/mode` (default `check`); a test overrides it
with `// mode:`. **Only `tests/lib/mode.sh` knows the command lines**; the
other scripts pass the mode name through.

```
mode    craft invocation for FILE                                ok_ means
parse   craft --json --parse-only FILE                           exit 0, no error/warning beyond // warn:
check   craft --json check FILE                                  same
typeck  craft --json check FILE (no --stop-after, so M3 runs)    same
borrowck craft --json check FILE (through M5's borrowck row)     same
compile craft --json build FILE --emit-only --emit-c             same, and the generated C
        --build-dir TMP/c                                       compiles with $CC -std=c11
                                                                -Wall -Wextra -pedantic
                                                                -Wno-unknown-pragmas -Werror
                                                                -I RUNTIME -c
run     craft --json build FILE -o PROG, then PROG ARGS < STDIN  build clean; exit = // exit: (default 0); stdout = // run: lines
```

- The `parse`, `check`, `typeck` and `borrowck` spellings come from
  M1/M2/M3/M5; `typeck` is `check` without `--stop-after`, and `borrowck` is
  the same `craft --check` invocation run through every Stage row (including
  M5's `borrowck` row after M4's `generics`). Keeping them as separate names
  lets a test say which stage it is about.
- `compile` asks `build` for the C, not `compile`: `craft compile` writes the
  unit's `.crafti` interface for other units (`cmd_compile.c`) and never emits C,
  so the older `compile FILE -o OUT` spelling produced no file and the C
  compiler was handed a missing input. `build --emit-only --emit-c` writes one
  C file per unit into `--build-dir` and prints each path on stdout; `c.out`
  keeps only the NDJSON diagnostic records, and every emitted file is compiled.
  A clean build that emitted no C fails the test, so this cannot regress to a
  silently skipped C compiler. The C flags mirror `build`'s own:
  `-std=c11` (the emitted C spells `_Alignof` and repeats a typedef, which
  `-std=c99 -pedantic` rejects) and `-Wno-unknown-pragmas` (the file's leading
  `#pragma STDC FP_CONTRACT ON`); `RUNTIME` is the compiler's `runtime/`
  directory, which holds `craft_trap.h` and `craft_str.h`.
- Sanitizer flags reach the C compiler through `CRAFT_CFLAGS` (§10); the
  runner never adds sanitizer flags itself.
- `// dump: KIND` (§13) changes the invocation: the runner runs
  `craft --dump-KIND FILE` (no `--json`) and compares stdout to the golden
  (§13). `mode_exec` writes the dump text to `TMP/c.out` in place of NDJSON.
  M5's dumps are checker dumps and run the `check` command explicitly:
  `dump: sir` -> `craft check --dump-sir FILE`, `dump: drops` ->
  `craft check --explain-drops FILE`, `dump: facts` ->
  `craft check --dump-facts FILE`; `dump: hir` uses `check --dump-hir -`.

**Mode-specific keys.** A mode may read extra keys from the same test header
— `mode.sh` receives the parsed header (§11). The task that adds a mode
declares its keys in this document (for example, the `proof` mode's
`// proof:` and `// report:` keys). A declared mode key is exempt from the
`qcheck` unknown-key warning (§8). A mode key that is not declared here is a
documentation bug: the declaring task must add it.

**Mode ownership.** M1 adds `parse`; M2 adds `check` and `script`; M5 adds
`borrowck`; M6 adds `compile` and `run`; M7 adds `proof` and `judge`; M10
adds `testmode`. One designated task per milestone edits
`tests/lib/mode.sh` and this document.
The runner scripts `run.sh`, `one.sh`, `check.sh`, `hdr.awk` and `diags.awk`
are not edited after M0.

## 10. Environment

The runner and its scripts use:

- `CRAFT` — the craft binary; default `build/craft` (relative to the
  compiler root, the directory holding the Makefile). `make test-conf` runs
  the runner from there.
- `CC` — the C compiler for `compile` mode; default `cc`.
- `TIMEOUT` — per-test time limit in seconds; default 20 (§6).
- `CRAFT_CFLAGS` — extra flags passed through to the C compiler for
  `compile` mode (M6); the runner passes them through unchanged.
- `CRAFT_REPO` — the repository root. Exported by the make targets; the
  scripts default it to the repo root derived from their own path
  (`compiler/tests/run.sh` → repo root is `../..`).
- `ASAN_OPTIONS=detect_leaks=1` and `UBSAN_OPTIONS=halt_on_error=1` —
  exported for tests that run a program, so a sanitizer report fails the run.

Non-empty stderr is never a failure by itself: the human form of the
diagnostics goes to stderr, `// dump:` runs read only stdout, and `check_ok`
decides from the exit status plus the NDJSON on stdout.

## 11. Script contracts

Each script has one job and a fixed interface:

- **`tests/run.sh`** — the dispatcher. Parses the flags of §2, enumerates the
  selected tests, runs them (serially, or up to `N` at once with `-j N`), buffers
  each test's lines, sorts, prints the result lines and the summary (§4), and
  applies the `// xfail:` conversion. `--selftest` runs §12. It prints no
  other output.
- **`tests/lib/one.sh AREA_DIR TESTPATH`** — runs one test in its own
  `mktemp -d` (cleaned up by a trap). It parses the header (`hdr.awk`),
  honours `skip`/`requires`/`files`/`bindings`/`timeout`, calls `mode.sh`
  and `check.sh`, and prints **exactly one** line per test run:
  `PASS|FAIL|SKIP area/name[: reason]`, and for a `// bindings:` test one
  `area/name@VALUE` line per value (§7). It exits 0 unless the script itself
  is broken (exit 2); a failing test is still exit 0 — the verdict is the
  line.
- **`tests/lib/hdr.awk`** — reads one `.craft` file, stops at the first
  non-`//` line, prints `KEY<TAB>VALUE` per directive (§8).
- **`tests/lib/diags.awk`** — reads NDJSON (stdin), prints
  `SEVERITY<TAB>ID<TAB>FILE<TAB>LINE<TAB>COL` per top-level object, where ID
  is the `E` code or `lint:NAME`. Nested notes and fix objects are ignored.
- **`tests/lib/notes.awk`** — reads the same NDJSON, prints one
  `note<TAB>ID<TAB>FILE<TAB>LINE<TAB>COL` per entry of a record's `notes`
  array, with the enclosing record's id and the note's own span. `check.sh`
  reads it together with `diags.awk` for `// note:` lines, so a nested note
  is asserted at its position (§6).
- **`tests/lib/mode.sh`** — defines `mode_exec MODE SRC TMP FLAGS...`. It
  receives the parsed header (one line per `KEY<TAB>VALUE` directive, in
  `TMP/hdr`) for dump/run/mode-specific keys. It writes `TMP/c.out` (NDJSON,
  or the dump text when the header has `// dump:`), `TMP/c.err`, `TMP/c.rc`,
  and for `run` also `TMP/p.out`, `TMP/p.err`, `TMP/p.rc`. It is the only
  place the craft command lines live (§9).
- **`tests/lib/check.sh`** — defines `check_ok`, `check_err`, `check_trap`,
  each taking the test's `TMP` directory and the header file. Each prints
  nothing on success; on failure it prints one reason line and returns 1.

## 12. Self-test

`--selftest` runs the runner over `tests/runner/cases/` with the stub
compiler `tests/runner/fake_craft` (no real `craft`), and compares the result
lines to each area's `expected.txt`. The fixtures include, for every
directive, positive cases that must come out `PASS` and negative cases that
must come out `FAIL`: wrong line, missing diagnostic, extra error, wrong
stdout, trap kind mismatch, golden mismatch. The self-test exits 0 only if
every area's result lines equal its `expected.txt`.

Every `expected.txt` ends with the area's summary line (§4).

The stub `tests/runner/fake_craft` reads the source file named on its command
line and acts on marker lines found in it:

```
// fake-diag: <one NDJSON line>   emit that NDJSON record (repeatable)
// fake-exit: N                   the stub's own exit status (default 0)
// fake-dump: TEXT                stdout for a --dump-KIND run (repeatable)
// fake-prog-out: TEXT            program stdout (build mode)
// fake-prog-err: TEXT            program stderr (build mode)
// fake-prog-exit: N              program exit status (build mode)
```

In build mode the stub writes the output file `PROG` as a shell script that
prints the `fake-prog-out` lines to stdout, the `fake-prog-err` lines to
stderr, and exits with `fake-prog-exit` (default 0). For check/parse-style
runs it writes the `fake-diag` NDJSON records to stdout and exits with
`fake-exit`. For `--dump-KIND` runs it writes the `fake-dump` text to stdout.

## 13. Golden files

A test with `// dump: KIND` compares the stdout of the dump invocation of
§9 (by default `craft --dump-KIND FILE`, no `--json`) to the golden file
`NAME.KIND` next to the test (for a directory test, `main.KIND` inside the
test directory). The checker dumps of §9 use their own flags (`sir` ->
`--dump-sir`, `drops` -> `--explain-drops`, `facts` -> `--dump-facts`, and
`hir` -> `check --dump-hir -`); the golden names are still `NAME.sir`,
`NAME.drops`, `NAME.facts`, `NAME.hir`. With `--update` (§2), the runner
rewrites the golden from the actual output instead of comparing. A test with
`// skip: REASON` is counted as skipped and is never run, golden comparison
included.

## 14. Q-rows

The traceability tag is always `// q: Qnnn`, one or more ids per test, and
only in test areas: `tests/runner/`, `tests/unit/` and `tests/cli/` are
skipped by `qcheck` (those trees are runner infrastructure and CLI tests; the
`// q:` lines inside runner fixtures are fixture data for the directive
parser, not coverage claims).

**Due map.** Each milestone writes `tests/qrows.d/<milestone>.txt` with
`Qn due Mk` lines, and optionally `Qn n/a REASON` waivers. A row is due at
the **earliest** milestone that declares it; a row declared nowhere is due at
M10. `tests/qrows.txt` holds only global `n/a` waivers (created empty; a row
waived there is waived at every milestone).

**`make qcheck`** prints the covered / waived / untested counts — covered
rows (referenced by at least one `// q:` in a test area), waived rows
(declared `n/a`), untested rows (declared due, neither covered nor waived) —
every untested row with the milestone it is due in, and, informationally,
the count of `E` codes in the `spec/language.md` §15.2 table with no `err_*`
test. It exits non-zero on unknown rows (an id referenced by a test that is
not a row of `tests/qrows.universe`). With `STRICT=1 DUE=Mk`, it also
exits non-zero on any row due at or before `Mk` with no covering test.

**`make qindex`** prints `Qn: tests...`, mapping each Q-row id to the
tests that carry its `// q:` tag.

## 15. How to add an area

Create `tests/<area>/mode` (one word, §9) plus the tests themselves.
Optionally, the milestone's designated task adds a `tests/qrows.d/` entry
(§14). Nothing else changes: no runner script, no Makefile edit, no other
document.

## 16. Conventions for tests and scripts

- POSIX sh only, `set -u`, no bashisms — no `local`, no `[[ ]]`, no arrays —
  so the scripts run under `dash` as well as bash.
- Every test runs in its own `mktemp -d` with a cleanup trap.
- Quote every variable expansion; word-split only where the contract says so
  (`// args:`, `// flags:`, `// bindings:`, `// files:`, `// requires:`,
  `// q:`).
- Test names are portable: lowercase, digits, underscores; no spaces.