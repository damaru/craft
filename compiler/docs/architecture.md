# Compiler architecture

The Craft compiler reads `.craft` sources and produces C99. This document fixes
the pipeline, the directory ownership and the rules a later milestone follows
when it adds a stage, a flag, a lint or a test area.

## Pipeline

```
src/driver/main.c        parse options, find the command, call it
src/driver/pipeline.c    load each file into the SrcMap, then run the stages
src/driver/cmds.c        command table: compile, check, build, link, test
```

A **stage** is one row in the `Stage` table in `pipeline.c`:

```c
typedef int (*StageFn)(Session *s, FileId root);   /* 0 continue, else stop */
```

The table ends with `{ NULL, NULL }`. A stage adds its diagnostics to
`Session::diags` and returns non-zero to stop the pipeline for that file.
M0 has an empty table: `compile` and `check` load the files and print
diagnostics only. M1 adds the parser row, M2 resolution, and so on.

Exit status: 0 (no errors), 1 (at least one error diagnostic, including a
denied lint), 2 (usage or I/O failure). Diagnostics go to stderr in human
form, or as NDJSON on stdout with `--json`.

## Directories

| Path | Holds |
|---|---|
| `src/base/` | allocation, source map, interning, diagnostics, containers, hashing, JSON, lints, diagnostic codes |
| `src/driver/` | option parsing, session, pipeline, commands, `--inject-diag` |
| `src/<area>/` | one directory per compiler stage or subsystem added by a later milestone |
| `tests/unit/` | C unit tests (`test_X.c`), built to `build/unit/test_X` |
| `tests/cli/` | end-to-end command-line tests |
| `tests/runner/` | the conformance runner's self-test and stub compiler |
| `tests/<area>/` | conformance tests (`ok_*`, `err_*`, `trap_*`) with a `mode` file |
| `docs/` | `testing.md`, `architecture.md`, `spec-issues.md`, format notes |
| `mk/` | make fragments |

## Include rule

A header includes headers of its own directory by bare name (`"tok.h"`) and
headers of another directory as `"dir/x.h"` (`"syntax/ast.h"`). Base headers
may be included bare from anywhere. The only include flags are
`-Isrc -Isrc/base`; no make fragment adds another one.

## Adding things

- **A stage**: add `StageFn` in your own `src/<area>/` file, then add one row
  to the `Stage` table in `pipeline.c`. Do it in your milestone's designated
  driver task.
- **A flag**: add a field in your own marked section of `Options` in
  `options.h`, add a row to `opt_table` in `options.c` (plain booleans and
  strings use `opt_set_bool`/`opt_set_str` with an offset wrapper).
- **A command**: add a row to `cmd_table` in `cmds.c` and put the code in
  your own `cmd_<name>.c`.
- **A lint**: add one row to `LINT_LIST` in `base/lint.h`; the table,
  `--list-lints` and `--lint` accept it automatically.
- **A diagnostic code**: the codes live in `base/codes.h`, generated from
  the `spec/language.md` §15.2 table. Do not invent numbers outside it.
- **A test area**: create `tests/<area>/mode` plus tests; see
  `docs/testing.md`.
- **A build rule**: add `mk/<area>.mk`; it may add targets and append to
  `ALL_TARGETS`/`TEST_TARGETS`, but not change `CFLAGS`, add include paths
  or build objects from `src/` (see `mk/README`).

## Decisions

**D1. Containers.** `vec.h` is header-only (token and node lists). `map.c`
keeps insertion order because `.crafti` files, mangled names and diagnostics
must be deterministic. `hash.c` carries the 64-bit hash and SHA-256 (embed
records, interface and source hashes). `json.c` is a writer only; `.crafti` and
target files are text, so no reader is provided until one is needed.
`strbuf.c` serves compile-time strings, `.crafti` writing and C emission.

**D1a. Compiler build ID and interface cache.** `tools/gen_build_id.sh`
generates `$(B)/gen/build_id.c` from the version, interface format version,
git commit, build profile and a deterministic source/runtime-header hash;
`driver/build_id.h` exposes it. Interfaces record `(build "...")` and a build
ID mismatch is stale. `sema/cache.c` computes content-addressed cache paths
(build ID + format + target/semantic configuration + source/import hashes) under
`--cache-dir` / `CRAFT_CACHE_DIR` / `$XDG_CACHE_HOME/craft` /
`~/.bash` (default), while `--sci-dir` keeps the explicit layout and
`--no-cache` uses a temporary cache. `driver/cmd_cache.c` implements clean and
verify.

**D2. One archive per tree.** `libbase.a` from `src/base/*.c`, `libcomp.a`
from the rest of `src/*/*.c` except `src/driver/main.c`, both by wildcard.
Directories are a source-organisation rule, not a link-time layering.

**D3. Runner implementation.** POSIX sh plus awk, no new dependency.
Diagnostics are read from our own NDJSON, whose key order is fixed, so a
small awk reader is reliable.

**D4. The Q-row index is derived.** Tests carry `// q: Qn` headers;
`make qindex` prints the mapping; the row universe is `tests/qrows.universe`. Per-milestone due and `n/a` lines live in
`tests/qrows.d/<milestone>.txt`, so parallel work does not share one file.

**D5. Diagnostic channel and exit codes.** Human form on stderr, NDJSON on
stdout with `--json`; exit 0/1/2 as above. One function in `pipeline.c`
selects the stream.

**D6. `diag.c` split by concern.** `diag.c` creates, sorts and prints;
`diag_note.c` attaches notes and fixes; `diag_lint.c` holds lint levels;
`json.c` owns escaping. `diag_int.h` is the private representation.
