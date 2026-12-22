# Plan: Rename Language from SafeC to Craft

**Status:** Proposed execution plan
**Scope:** Compiler binary & internals, runtime headers/archives, prelude & stdlib, conformance/unit/CLI tests, `ext-tests/`, `examples/`, `book/`, `spec/`, `docs/`, and top-level repo metadata.

---

## 1. Decisions to Lock Before Starting

Confirm these 4 naming choices before running Phase 1 (defaults recommended below):

| Surface | Current (`SafeC`) | Recommended (`Craft`) | Alternatives |
|---|---|---|---|
| **Language name** | `SafeC` | `Craft` | — |
| **CLI binary & tools** | `safec`, `scparse` | `craft`, `craftparse` | `craftc` |
| **Source / interface extensions** | `.sc`, `.sci` | **`.craft`, `.crafti`** *(locked)* | — |
| **Runtime archive & headers** | `libsafec.a`, `safec_*.h`, `libsc_*.a` | `libcraft.a`, `craft_*.h`, `libcraft_*.a` | — |
| **Emitted C symbol prefix** | `sc_*` (`sc_U...`, `sc_trap*`, `sc_dyn*`) | **Keep `sc_` in Phases 1–5**, optionally rename to `cr_` / `craft_` in Phase 6b | Immediate `craft_` rename (larger golden churn) |
| **Manifest / lockfile (future)** | `safec.toml` / `safec.lock` | `craft.toml` / `craft.lock` | — |
| **Markdown code fence** | ```` ```safec ```` | ```` ```craft ```` | — |
| **Environment variables** | `SAFEC_*` | `CRAFT_*` | — |

---

## 2. Repository Blast Radius (Surveyed)

| Area | Files with `safec`/`SafeC` | `.sc` / `.sci` files | Notes |
|---|---:|---:|---|
| `compiler/` | ~1,166 | ~1,800 `.sc` + ~226 `.sci` | Binary, `Makefile`, `mk/*.mk`, `ci.sh`, runtime headers, prelude, stdlib, tests |
| `spec/` | 53 | — | Normative language/grammar/lib specs & proposals |
| `book/` | 23 | ~60 `.sc` | Chapters, `book.toml`, `examples/`, `verify.sh` |
| `examples/` | 358 | ~60 `.sc` | Standalone demos (`3dbox`, `json_rpc`, `print`, etc.) + `build.sh` |
| `ext-tests/` | ~9,248 | ~8,000 `.sc` | Ported C/GCC/Clang/Zig test suites + `run.sh` |
| `docs/` | 39 | — | Design notes and plans |
| Top-level | `README.md`, `AGENTS.md` | — | Repo docs & agent instructions |
| **Do NOT touch** | `refs/`, `experiments/` | — | Upstream reference repos & legacy prototypes |

Hardcoded `.sc` / `.sci` extension checks in `compiler/src/` are concentrated in just **9 files**:
- `compiler/src/driver/build_plan.c`
- `compiler/src/driver/cmd_link.c`
- `compiler/src/sema/build_order.c`
- `compiler/src/sema/stale.c`
- `compiler/src/sema/builtin_ty.c` (`std/meta.sc`)
- `compiler/src/sema/hir_build_fn.c` (`std/meta.sc`)
- `compiler/src/ct/expand_call.c` (`std/meta.sc`)
- `compiler/src/ct/intrinsic.c`
- `compiler/src/check/growth.c`

---

## 3. Phased Migration Plan (CI-Green After Every Phase)

Using a **dual-accept transition** avoids a single 10,000-file flag-day commit and keeps `make -C compiler test` passing at every commit.

### Phase 1 — Dual-Accept Compiler & Build System
Make the compiler and build system understand both old and new names simultaneously:
1. **Extensions:** Add a shared helper in `base/` (e.g. `src_ext_is_source(path)` / `src_ext_is_iface(path)`) accepting both `.craft` and `.sc` (and `.crafti` / `.sci`), and replace hardcoded `.sc`/`.sci` checks in the 9 files above.
2. **Binaries & Archives (`compiler/Makefile`, `compiler/mk/*.mk`):**
   - Build `build/craft`, `build/craftparse`, `build/libcraft.a`.
   - Create temporary symlinks `build/safec -> craft` and `build/libsafec.a -> libcraft.a` during Phases 1–5.
3. **CLI & Diagnostics (`src/driver/`):**
   - Update usage text, `--version`, and error prefixes from `safec:` to `craft:`.
   - Accept both `--dump-craft-c` and `--dump-safec-c`, and both `CRAFT_*` and `SAFEC_*` env vars.
4. **Verify:** `sh compiler/ci.sh --only gcc` passes 100%.

### Phase 2 — Prelude, Standard Library, and Runtime Headers
1. **Prelude (`compiler/prelude/`):**
   - Update `tools/gen_ints.sh`, `tools/gen_laws.sh`, `tools/check_prelude.sh` to emit `.craft` files and invoke `build/craft`.
   - `git mv` `compiler/prelude/*.sc` -> `*.craft` and regenerate `ints.craft` / `laws.craft`.
   - Update `src/sema/prelude.c` default prelude filenames.
2. **Standard Library (`compiler/std/`):**
   - `git mv` `compiler/std/*.sc` -> `*.craft` (and remove/regenerate any committed `.sci` -> `.crafti` if tracked).
   - Update `include(std/foo.sc)` -> `include(std/foo.craft)` across `compiler/std/` and `compiler/src/`.
3. **Runtime Headers & Sources (`compiler/runtime/`):**
   - `git mv` `compiler/runtime/safec_*.{c,h}` and `compiler/runtime/include/safec_*.h` -> `craft_*.{c,h}`.
   - Update `#include "safec_*.h"` across `compiler/runtime/` and `compiler/src/lower/emit_hdrs.c` / `driver/ccinv.c` / `driver/paths.c`.
   - Update `compiler/runtime/{gc,os,thread,math,dyn,json,mem,trap,testrun,platform}` config headers (`safec_<area>_conf.h` -> `craft_<area>_conf.h`).
4. **Verify:** `make -C compiler build hdrcheck` and `sh compiler/tools/check_prelude.sh` pass cleanly.

### Phase 3 — Compiler Test Suites (`compiler/tests/`)
1. **Runner & Scripts:** Update `compiler/tests/run.sh`, `qcheck.sh`, `tests/runner/`, `tests/cli/`, and `tests/build/incremental/run.sh` to invoke `build/craft` and discover `*.craft` files.
2. **Conformance Tests:** Scripted `git mv` of all `compiler/tests/**/*.sc` -> `*.craft` and mechanical rewrite of internal `include("...sc")` / `include(std/...sc)` directives and `safec:` CLI expectations.
3. **Golden Updates:** Run `sh compiler/tests/run.sh --update` on affected golden tests (`tests/emit/`, `tests/meta/`, etc.) and review the diff to ensure only filenames/headers changed (no semantic regressions).
4. **Verify:** `make -C compiler test` + `make -C compiler qcheck` pass 100%.

### Phase 4 — Examples, Book, and External Tests
1. **`examples/`:**
   - `git mv` `examples/**/*.sc` -> `*.craft`, update `include(...)`, `build.sh`, `README.md`, and `examples/3dbox/` (`safec-issues.md` -> `craft-issues.md`).
   - Build & run key examples (`examples/hello`, `examples/print`, `examples/json_rpc`, `examples/3dbox`).
2. **`book/`:**
   - `git mv` `book/examples/**/*.sc` -> `*.craft`.
   - Update `book/book.toml`, `book/*.md`, `book/llm-guide.md` (`SafeC` -> `Craft`, `safec` -> `craft`, ```` ```safec ```` -> ```` ```craft ````, `.sc` -> `.craft`).
   - Update `book/verify.sh` and run `bash book/verify.sh` until 100% green.
3. **`ext-tests/`:**
   - Batch `git mv` of `.sc` -> `.craft` across `ext-tests/` and update `ext-tests/run.sh` (`SAFEC` -> `CRAFT`, `.sc` -> `.craft`).
   - Run `sh ext-tests/run.sh -j 8` and confirm parity with pre-rename pass counts.

### Phase 5 — Specification, Docs, Proposals, and Repo Metadata
1. **`spec/`:** Update `spec/*.md`, `spec/lib/*.md`, and `spec/proposals/*.md` (`SafeC` -> `Craft`, `safec` -> `craft`, `.sc`/`.sci` -> `.craft`/`.crafti`, ```` ```safec ```` -> ```` ```craft ````).
2. **`compiler/docs/`:** Update `architecture.md`, `testing.md`, `spec-issues.md`, `*-progress.md`, and `mk/README`.
3. **Top-level:** Update `README.md` and `AGENTS.md`.
4. **Historical `docs/plans/compiler-m*.md`:** Add a short header note (*"Historical milestone plan written under the working name SafeC, now Craft"*) rather than rewriting ~1 MB of archival milestone plans; update active forward-looking plans (`syntax-lib-and-dyn-vm.md`, `multi-backend-codegen.md`).

### Phase 6 — Remove Transition Shims & Full Audit
1. **Remove compatibility shims:**
   - Delete `build/safec` and `build/libsafec.a` symlinks in `compiler/Makefile`.
   - Remove `.sc`/`.sci` fallback acceptance, `SAFEC_*` env fallback, and `--dump-safec-c` alias.
2. **Optional Phase 6b — Internal C Symbol & Guard Cleanup:**
   - Rename `SC_*` C include guards (`SC_SYNTAX_AST_H` -> `CRAFT_SYNTAX_AST_H`) and emitted C prefixes (`sc_` -> `craft_` / `cr_` in `mangle.c`, `demangle.c`, `cnames.c`, `runtime/`) + refresh `tests/emit/` goldens.
   - *(Can be deferred to a separate follow-up PR since `sc_` is an internal C ABI detail and invisible to Craft users.)*
3. **Final Verification Matrix:**
   - `sh compiler/ci.sh` (`{gcc, clang} × {debug+ASan/UBSan, -O2 release}`)
   - `make -C compiler hdrcheck qcheck`
   - `sh compiler/tools/check_prelude.sh`
   - `bash book/verify.sh`
   - `sh ext-tests/run.sh -j 8`
   - Stray-reference audit:
     ```sh
     grep -rni "safec" compiler/ spec/ book/ examples/ README.md AGENTS.md
     find compiler spec book examples ext-tests -name "*.sc" -o -name "*.sci"
     ```

---

## 4. Risks & Mitigations

| Risk | Mitigation |
|---|---|
| **Accidental modification of `refs/` or `experiments/`** | Always pass explicit directory lists (`compiler/ spec/ book/ examples/ ext-tests/`) to rename scripts; never run blind repo-wide `sed`. |
| **Breaking git rename detection** | Commit pure `git mv` file renames separately from content edits when touching large trees (`ext-tests/`, `compiler/tests/`) so `git log --follow` stays intact. |
| **Corrupting string literals or C identifiers containing `sc`** | Never blindly replace `sc` — only replace bounded tokens (`SafeC`, `safec`, `SAFEC`, `.sc\b`, `.sci\b`, `safec_`). |
| **Stale `.sci` / `build/` caches during transition** | Run `make -C compiler clean` and purge stray `.sci` files at Phase 2 and Phase 6 boundaries. |
| **Concurrent work by another agent** | Execute the rename in a dedicated git worktree (`git worktree add ../craft-rename -b feat/rename-to-craft`) and rebase/merge once active feature branches land. |
