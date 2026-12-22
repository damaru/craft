# AGENTS.md

Guidance for AI coding agents working in the Craft repository.

## Project Overview

Craft is a systems programming language based on C that compiles to C99. It replaces unsafe, implicit, or inconsistent parts of C with explicit types, ownership/borrowing, generics and requirements, laws/proofs, and compile-time functions/macros (no C preprocessor).

- **Normative specification**: `spec/` (`spec/language.md`, `spec/grammar.md`, `spec/rules.md`, `spec/borrow-checker.md`, `spec/generics.md`, `spec/modules-and-tooling.md`, etc.). Where code or older docs disagree with `spec/`, the spec takes precedence.
- **Compiler**: `compiler/` — written in strict C11, actively developed across milestones (M0–M10). *(Note: the root `README.md` predates the compiler implementation.)*
- **Spec ambiguities**: Any point where the spec is silent, ambiguous, or contradictory and the compiler had to choose is tracked in `compiler/docs/spec-issues.md` (`SI-nnn`). Record new decisions there rather than diverging silently.

## Repository Layout

| Path | Purpose |
|---|---|
| `spec/` | Normative language specification, grammar, rules, borrow-checker, examples, proposals. |
| `compiler/` | The `craft` C11 compiler, runtime (`libcraft.a`), prelude, stdlib, tools, and test suites. |
| `compiler/src/` | Compiler source trees: `base/`, `driver/`, `syntax/`, `ct/`, `sema/`, `lower/`. |
| `compiler/runtime/` | Native runtime C sources built into `libcraft.a` (`craft_rt.c`, `craft_bounds.c`, `craft_str.c`). |
| `compiler/prelude/` | Compiler-provided prelude `.craft` units (`ints.craft` and `laws.craft` are generated). |
| `compiler/std/` | Standard library units (`meta.craft`, `target.craft`, ...). |
| `compiler/tools/` | Helper tools and generators (`craftparse.c`, `cinctool.c`, `gen_ints.sh`, `gen_laws.sh`, `check_prelude.sh`). |
| `compiler/docs/` | Compiler architecture, testing contract, format specs, and `spec-issues.md`. |
| `book/` | Craft language book (mdBook), `llm-guide.md`, standalone `examples/`, and `verify.sh`. |
| `docs/` | Compiler design docs (`docs/design/`) and milestone implementation plans (`docs/plans/`). |
| `ext-tests/` | External C/Clang/GCC/Zig test suites ported to Craft. |
| `experiments/` | Early prototypes (`prototype/`, `borrowck/`, `spike/`). Legacy reference only. |
| `research-docs/` | Non-normative background notes and surveys. |
| `refs/` | Upstream reference repos (Rust, Zig, c-testsuite) — do not modify. |

## Build & Test Commands

Run compiler commands from the repo root using `make -C compiler ...` (or from inside `compiler/`).

### Building
```sh
make -C compiler              # Build libbase.a, libcomp.a, build/craft, and tools (craftparse, cinctool)
make -C compiler build        # Build everything above plus build/libcraft.a (needed for `craft build`)
make -C compiler clean        # Remove compiler/build
```
Default flags: `CC=cc`, `OPT=-O0`, `SAN='-fsanitize=address,undefined -fno-sanitize-recover=all'`, with `ASAN_OPTIONS=detect_leaks=1` and `UBSAN_OPTIONS=halt_on_error=1`.

### Testing
```sh
make -C compiler test                       # Full suite: test-unit, test-conf, test-cli, fragment tests
make -C compiler test-unit                  # All C unit tests (compiler/tests/unit/test_*.c)
make -C compiler test-unit ONLY=test_foo    # Build and run a single unit test
make -C compiler test-conf                  # Runner selftest + all conformance areas
make -C compiler test-cli                   # End-to-end CLI tests
make -C compiler hdrcheck                   # Verify every src/*/*.h and runtime/*.h compiles standalone
make -C compiler qcheck                     # Validate Q-row coverage and test directive keys
make -C compiler qindex                     # Print derived Annex A Q-row test index
```

### Targeted Conformance Runs
```sh
sh compiler/tests/run.sh -v AREA            # Run one conformance area with verbose failure output
sh compiler/tests/run.sh -v AREA/ok_foo     # Run a single conformance test (omit .sc)
sh compiler/tests/run.sh -j 8               # Parallel run (output is deterministic and sorted)
sh compiler/tests/run.sh --update AREA/test # Update golden file for a `// dump:` test
```

### Full CI Matrix
```sh
sh compiler/ci.sh                           # Clean build & test on {gcc, clang} x {debug+san, opt+release}
sh compiler/ci.sh --only gcc                # Single compiler matrix
```

### Other Verification Scripts
```sh
sh compiler/tools/check_prelude.sh          # Check prelude generated-file freshness and `--parse-only`
bash book/verify.sh                         # Verify book links, example sync, retired-syntax lint, parse-only
sh ext-tests/run.sh -j 8                    # Run ported external test suites
```

## Compiler Architecture & Build Contract

See `compiler/docs/architecture.md` and `compiler/mk/README` for full details.

- **Two static archives**: `libbase.a` (`src/base/*.c`) and `libcomp.a` (all other `src/*/*.c` except `src/driver/main.c`), collected by wildcard. Adding a `.c` file or new `src/<area>/` directory requires **no Makefile edit**. Object files are archived as `<dir>__<name>.o` so basenames may repeat across directories.
- **Make fragments (`compiler/mk/*.mk`)**: Do not edit `compiler/Makefile` for area-specific rules; add or edit a fragment in `compiler/mk/`. Fragments may add targets and append to `ALL_TARGETS`/`TEST_TARGETS`, but **must not** modify `CFLAGS`, add `-I` flags, or compile objects from `src/`.
- **Include rule**: Only `-Isrc -Isrc/base` are passed to the compiler:
  - Same directory: bare name (`"tok.h"`).
  - Cross-directory: `"dir/x.h"` (e.g., `"syntax/ast.h"`).
  - `src/base/` headers: bare name from anywhere (`"arena.h"`, `"base.h"`).
  - Every header must compile standalone (`make -C compiler hdrcheck`).
- **Extension points**:
  - **Stage**: Implement `StageFn` in `src/<area>/`, register in `src/driver/pipeline.c` (or `cmd_check.c` / `cmd_compile.c` / `cmd_build.c` for semantic/build pipelines).
  - **CLI flag**: Add field to `Options` in `src/driver/options.h` and row to `opt_table` in `src/driver/options.c`.
  - **Command**: Add `cmd_<name>.c` and register in `cmd_table` in `src/driver/cmds.c`.
  - **Lint**: Add a row to `LINT_LIST` in `src/base/lint.h`.
  - **Diagnostic code**: Defined in `src/base/codes.h` from `spec/language.md` §15.2. **Do not invent codes outside the spec table.**

## Coding Standards & Invariants

- **Strict C11 & Sanitizers**: All compiler code builds with `-std=c11 -Wall -Wextra -Wpedantic -Werror`. Fix all warnings, ASan leaks, and UBSan errors. (`libcraft.a` is compiled without sanitizer flags so generated user binaries don't require the sanitizer runtime.)
- **No `docs/plans` references in code or tests**: `compiler/ci.sh` greps `compiler/src/` and `compiler/tests/` for `docs/plans` and **fails CI** if any match exists. Reference spec sections (`spec/language.md §...`, `Qnnn`) or `compiler/docs/` instead.
- **Determinism**: Diagnostics, `.crafti` interfaces, and mangled names must be deterministic. Use `base/map.h` (insertion-ordered) rather than unordered hashing where iteration order affects output.
- **Memory & overflow safety**: Use `base/arena.h` for AST/HIR/compiler-phase allocations, and `xmalloc`/`xcalloc`/`base_calloc_n`/`base_realloc_n`/`base_cap_grow` from `base/base.h` for checked heap allocations.
- **Diagnostic channels & exit codes**: Human diagnostics go to `stderr`; `--json` emits NDJSON to `stdout`. Exit `0` (clean), `1` (error diagnostic or denied lint), `2` (usage or I/O failure).
- **Generated prelude files**: `compiler/prelude/ints.craft` and `compiler/prelude/laws.craft` are generated and committed. Edit `compiler/tools/gen_ints.sh` or `compiler/tools/laws.tab` / `gen_laws.sh` and regenerate:
  ```sh
  sh compiler/tools/gen_ints.sh > compiler/prelude/ints.craft
  sh compiler/tools/gen_laws.sh > compiler/prelude/laws.craft
  ```
- **Book examples**: Code blocks in `book/*.md` referencing `book/examples/.../*.craft` must match the standalone `.craft` files verbatim and avoid retired syntax (`#include`, `fn @`, `switch (...)`). Run `bash book/verify.sh` after editing book chapters or examples.

## Conformance Test Conventions

See `compiler/docs/testing.md` for the complete normative contract.

- **Test layout**: Each area is a directory `compiler/tests/<area>/` with a one-word `mode` file (default `check`) and tests named:
  - `ok_NAME.craft` (or `g_NAME.craft`) — must succeed (exit 0, no unexpected warnings).
  - `err_NAME.craft` — must fail (exit 1) with exact error multiset matching `// expect:`.
  - `trap_NAME.craft` — builds cleanly, runs, and aborts (exit 134) with `FILE:LINE:COL: trap: KIND...`.
  - Directory variants (`ok_NAME/`, `err_NAME/`, `trap_NAME/`) with `main.craft` entry point are passed `-I` for multi-unit tests.
- **Header directives**: Placed in the leading `//` comment block (stops at first non-`//` line):
  - `// expect: E105 line 7 [col C] [file util.craft]` or `lint:NAME`
  - `// warn:` / `// note:` (same format as `expect:`)
  - `// run:` (expected stdout line, repeatable), `// args:`, `// stdin:`, `// exit: N`, `// trap: KIND`
  - `// flags:`, `// mode:`, `// dump: KIND`, `// xfail: reason`, `// skip: reason`, `// requires:`, `// files:`, `// timeout: N`, `// q: Q12 Q40`
- **Matching**: The runner judges tests solely from `craft --json` NDJSON output. Keep Q-row annotations (`// q:`) accurate and run `make -C compiler qcheck` after adding or editing tests.

## Key Reference Documents

- `compiler/docs/architecture.md` — pipeline, directories, include rules, design decisions
- `compiler/docs/testing.md` — conformance runner specification and directives
- `compiler/mk/README` — Makefile archive and fragment contract
- `compiler/docs/spec-issues.md` — recorded spec ambiguities and implemented resolutions
- `spec/language.md` & `spec/grammar.md` — normative language and EBNF grammar
- `book/llm-guide.md` — concise Craft syntax and EBNF quick reference
