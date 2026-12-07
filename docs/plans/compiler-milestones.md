# SafeC compiler: milestone plans index

Status: draft (reconciled 2026-12-07)
Parent: `docs/plans/safec-compiler.md` (milestones M0–M10)
Done: `docs/plans/compiler-base.md` (M0 base slice: arena, intern, srcmap, diag; commit 96188d7)

## 1. How to use

Each milestone has one plan. A plan is split into **stages**. A stage is one `/execute` run: 10–40 small tasks in batches (`[scaffold]`, `[code-N]`, `[test]`, `[review]`) that end with `make -C compiler test` green, merged as one unit. Run a stage only when every prerequisite stage in §3 is merged. Stages in the same wave (§4) can run at the same time, each with its own worker pool and integration worktree.

## 2. Plans

| Milestone | Plan | Stages | Tasks | Widest batch |
|---|---|---|---|---|
| M0 scaffold (rest) | `compiler-m0-scaffold.md` | 3 | 50 | 10 |
| M1 front end | `compiler-m1-front-end.md` | 3 | 106 | 18 |
| M2 resolve, modules, CT | `compiler-m2-resolve-modules-ct.md` | 7 | 200 | 16 |
| M3 core types | `compiler-m3-core-types.md` | 5 | 120 | 16 |
| M4 generics, requirements | `compiler-m4-generics-requirements.md` | 5 | 108 | 12 |
| M5 SIR, borrow checker | `compiler-m5-sir-borrowck.md` | 5 | 142 | 18 |
| M6 emission, build, runtime | `compiler-m6-emit-build.md` | 9 | 231 | 22 |
| M7 proofs, judge | `compiler-m7-proofs.md` | 5 | 164 | 21 |
| M8 linking, bindings | `compiler-m8-link-bindings.md` | 9 | 251 | 26 |
| M9 concurrency | `compiler-m9-concurrency.md` | 7 | 131 | 15 |
| M10 dyn, `safec test`, conformance | `compiler-m10-dyn-test-conformance.md` | 8 | 207 | 25 |
| **Total** | | **66** | **1710** | |

## 3. Stage prerequisites

"Needs" lists stages that must be merged first. Where a plan says a stage may start after only a prerequisite's `[scaffold]` batch, that is noted.

| Stage | Content | Needs |
|---|---|---|
| M0a | Makefile (`-include mk/*.mk`), `tests/run.sh`, qcheck, CI, docs | — |
| M0b | `vec`/`map`/`hash`/`json`/`strbuf`, lint table, diag notes/fix/lint | — |
| M0c | `safec` driver: options, pipeline Stage table, session | M0a, M0b |
| M1a | lexer, AST, dump, `scparse`, `parse` stage | M0 |
| M1b | parser (area files), error recovery | M1a (scaffold enough for code; all of M1a for tests) |
| M1c | grammar conformance, prototype suite port | M1b (its first two batches can run beside M1b) |
| M2a | HIR and sema headers, tcfg, hygiene table | M0, M1a (`ast.h`) |
| M2b | resolver, scopes, prelude skeleton, modules | M2a, M1b |
| M2f | cinclude | M2a |
| M2c | `.sci` write/read, staleness, `compile` command | M2b |
| M2d | CT interpreter core | M2b |
| M2e | quote, splice, hygiene, meta, embed, layout | M2d (layout via stub until M6a) |
| M2g | integration, m4 port | M2c, M2e, M2f |
| M3a | types, inference, traits, exhaustiveness (no HIR) | M0 |
| M3b | typer spine | M3a, M2 HIR (M2b) |
| M3c | patterns, match, closures, builtins | M3b |
| M3d | sugar, methods, level-0 satisfactions, examples | M3b |
| M3e | close-out | M3c, M3d |
| M4a | requirement core (type level) | M3a (`types.h`, `typer.h`) |
| M4p | prelude sources (edits M2's `core.sc`) | M2b, M1 |
| M4b | HIR integration, conformance | M4a, M4p, M2, M3 |
| M4c | trait objects | M4a |
| M4d | prelude gate, stubs, `map.sc` | M4b, M4c, M4p |
| M5a | SIR, builder, dump | M2, M3, M4 |
| M5b / M5c / M5d | ownership & drops / regions / closures, unsafe, Send/Sync, facts | M5a |
| M5e | borrow-check integration, ported tests | M5b, M5c, M5d |
| M6a | target config, layout, C compiler driver | M0, M2a (`tcfg.h`) |
| M6r1 | libsafec core headers, trap, platform, mem*, minimal `single` | M0 |
| M6b | mangling, C names, writer, helpers | M6a |
| M6r2 | `posix`/`stdc` OS bindings | M6r1 |
| M6d1 | `.sci` data, build plan, link, `sc_program_init`, CLI | M6a, M6r1, M2 |
| M6c1 | mono, C types, SIR emission | M3, M4, M5, M6a, M6b, M6d1 |
| M6c2 | intrinsics, drop glue, closures, vtables, requires, main | M6c1 |
| M6d2 | unit pipeline, `@sats`/`@inline`, summaries | M6c1, M4 |
| M6e | conformance (`cat`, sanitizer matrix) | all M6 stages |
| M7a | core IR, core-file format, elaboration | M2, M3, M4 |
| M7b | evaluator, `by test`, report, gate | M7a |
| M7c | normaliser, proof checker, termination | M7a |
| M7d | `judge` (does not read `src/proof`) | M7a tasks a06, a09 only |
| M7e | contracts, sat laws, C.3a, core file, judge in loop | M7b, M7c, M7d, M5, M6 |
| M8a | `mk/rt_*.mk`, GC adapter, family headers, `none` stubs | M6r1 (scaffold first) |
| M8b | `posix` + `c11` thread bindings | M8a scaffold, M9.0 |
| M8c | math source selection (user gate), vendoring, f64 | M8a scaffold; vendoring after user approval of c00 |
| M8d / M8e | math f32 / exact operations | M8c |
| M8f | C compiler identity, FP flags, E409, presets | M6 driver (M6d1), M2 interface |
| M8g | capabilities on M6's summaries, `@defs`, E214 | M2, M3/M4, M5, M6 mono + `sumry.h` (M6d2) |
| M8h | linked set, coherence, program init, multi-unit | M8g, M8f (end-to-end tests: M8a–M8e) |
| M8i | freestanding preset, E214 suite, docs | M8h, all runtime stages |
| M9.0 | contracts: completes `safec_thread.h` (ABI-1) | M0, M6r1 |
| M9a | typing | M9.0, M3 |
| M9b | SIR and checks | M9.0, M5 |
| M9c | lowering | M9.0, M6c1 |
| M9d | runtime `single` | M9.0 |
| M9f | `std/atomic.sc`, `std/sync.sc` | M9.0 |
| M9g | integration, ch-11 e2e | M9a–M9d, M9f, M8b |
| M10a | Dyn/JSON C runtime | M0 |
| M10b | `std/dyn.sc`, `std/json.sc`, `json.lit` | M10a; M2, M4, M6 for tests |
| M10c | dynamic-file desugaring (DynHooks) | M10b, M3, M8 |
| M10d | `safec test` runner, `std/test`, `std/assert` | M2, M6, M8 (M1 for test items) |
| M10e | Q-row extras, `echeck`, examples runner | M0 |
| M10f / M10g | Annex A row tests (43 groups) | M10e; M1–M9 |
| M10h | examples manifests, final gate | all of the above; library plan for `requires: std/x` examples |

## 4. Suggested waves

Derived from §3. Within a wave every stage's prerequisites are merged by the end of the previous wave. Total pool size per wave is the sum of the stage pools; trim a wave if the machine cannot host it.

| Wave | Stages |
|---|---|
| 1 | M0a, M0b |
| 2 | M0c, M1a, M3a, M6r1, M10a, M10e |
| 3 | M1b (+ M1c test authoring), M2a, M4a, M6r2, M8a, M9.0 |
| 4 | M1c, M2b, M2f, M4c, M6a, M8b, M8c, M9d, M9f |
| 5 | M2c, M2d, M3b, M4p, M6b, M8d, M8e |
| 6 | M2e, M3c, M3d, M4b, M6d1 |
| 7 | M2g, M3e, M4d, M8f |
| 8 | M5a, M7a, M9a |
| 9 | M5b, M5c, M5d, M7b, M7c, M7d |
| 10 | M5e |
| 11 | M6c1, M9b |
| 12 | M6c2, M6d2, M9c, M10d, M10b |
| 13 | M6e, M7e, M8g, M10c |
| 14 | M8h, M9g, M10f, M10g |
| 15 | M8i, M10h |

**Critical path** (compiler core): M0 → M1a → M1b → M2a → M2b → M3b → M3c/M3d → M4b → M5a → M5b/c/d → M5e → M6c1 → M6c2/M6d2 → M8g → M8h → M10f/g → M10h. Runtime, math, `judge` and test-writing stages fill the waves beside it.

## 5. Interface ownership

| Header / file | Owner | Notes |
|---|---|---|
| `src/base/*` (arena, intern, srcmap, diag, vec, map, hash+SHA-256, json writer, strbuf, lint) | M0 | M5 adds the `unreachable_code` lint row |
| `src/driver/main.c`, `options.c`, `pipeline.c`, `session.h` | M0c | later milestones add rows only |
| `src/syntax/` (`tok.h`, `lexer.h`, `ast.h` incl. `ast_splice_subst`, `parser.h`, `parser_state.h`, `lit.h`) | M1 | |
| `src/sema/hir.h` (`HirDef`/`HirItem`, `HirExpr` `HX_*`, `HirTy`, `HirPat`, `HirStmt`, `HirBlock`, `HirUnit`, `HirLocal`), `sema.h`, `resolve.h`, `modules.h`, `interface.h`, `cinclude.h`, `prelude.h`, `tcfg.h` (`TargetCfg`, config hash) | M2 | |
| `src/ct/` (`value.h`, `ct.h`, `hyg.h`), `src/driver/cmds.h`, `cmd_check.c`, `cmd_compile.c` | M2 | M6 adds build/link commands to `cmds.h` |
| `src/sema/types.h`, `infer.h`, `traits.h`, `pat.h`, `typer.h` (SatHost, weak M4 hooks, DynHooks, `tc_register_ext`, `LayoutTypeOps`) | M3 | kind ranges: HIR < 0x100 ≤ M3 core < 0x200 (`HK_EXT_BASE`) ≤ M9/M10 kinds |
| `src/sema/reqs.h`, `generics.h`, `tyops.h`, `dynobj.h` | M4 | |
| `src/sir/sir.h` (`SirBody`, `ST_*`, `SirTerm` `cond`/`cond_whole`, `RV_*`, `PJ_*`), `sirbuild.h` (`bld_scope_pre_exit`) | M5 | |
| `src/check/check.h` (`sendsync_is_send/sync`, `check_register_gen_hooks`), `facts.h` (`BodyFacts`, `FactEvent`) | M5 | |
| `src/lower/*.h` (`emit.h`, `mono.h`, `mangle.h`, …), `src/driver/target.h`, `ccdrv.h`, `build.h`, `link.h`, `sumry.h`, `unit_pipe.c` | M6 | `unit_pipe.c` is M7's one edit point |
| `runtime/include/safec_{base,platform,trap,os,gc,math,thread}.h`, `mk/runtime.mk` | M6 | `safec_thread.h` completed by M9.0; GC and math implemented by M8 |
| `src/proof/*.h`, `judge/`, `compiler/docs/core-format.md` | M7 | |
| `src/caps/`, `src/link/`, `src/driver/{ccid,fpflags,bindtab,ldmsg}.h`, `runtime/thread/{posix,c11}`, math implementation, `mk/rt_*.mk` | M8 | `SAFEC_CFLAGS` / `--cc-flag` |
| `src/{sema,sir,check,lower}/conc*`, `runtime/thread/single`, `std/atomic.sc`, `std/sync.sc` | M9 | |
| `src/dyn/`, `src/testmode/`, `runtime/include/safec_{dyn,json,test}.h`, `std/{dyn,json,test,assert}.sc` | M10 | |
| `prelude/core.sc` | M2 skeleton, M4 completes | |
| `prelude/{reqs,builtins,ints,floats,cmp,index,laws}.sc` | M4 | M7 adds proofs/modes to `laws.sc` |

**`.sci` sections:** `@config`, `@decls` (M2); `@sats`, `@inline` (M4); `@laws` (M7); `@fnsum` (M6 data, M8 capability bits); `@defs` (M8). New sections only through `iface_register_kind`; unknown sections are preserved.

## 6. Rules for every plan

1. **Makefile:** only M0 edits `compiler/Makefile`. Each area adds `mk/<area>.mk` (picked up by `-include mk/*.mk`) and appends to `TEST_TARGETS`.
2. **Tests:** one runner, M0's `tests/run.sh`. Directives: `expect`, `warn`, `run`, `args`, `stdin`, `exit`, `trap`, `timeout`, `flags`, `mode`, `dump`, `skip`, `xfail`, `requires`, `files`, `bindings`, `q`. Unknown keys are ignored. A milestone adds areas with a `mode` file. New modes come from **one designated task per milestone** editing `tests/lib/mode.sh`.
3. **Annex A rows:** tests name rows with `// q: Qnnn`. There are 184 rows (Q1–Q186 without Q14–Q17 and Q159, plus Q-P1..Q-P3). Waivers go in `tests/qrows.d/<milestone>.txt`; there is no shared row file. Each milestone ends with `make qcheck STRICT=1 DUE=Mk`.
4. **Spec issues:** one designated task per stage edits `compiler/docs/spec-issues.md`. Each plan's Open questions feed it.
5. **Driver:** add flag rows to `options.c` and Stage rows to `pipeline.c`; never create another `main.c`. Command files go in `src/driver/cmd_*.c`, declared in `cmds.h`.
6. **Names:** use the owner's Interfaces section (see §5). A consuming plan's first scaffold task binds any name the plan still guesses.
7. **Cross-milestone edits:** a file owned by another milestone is edited by one dedicated task, named in the plan. Such stages must not run at the same time as the owner's stage that writes the file.

## 7. Decisions and open items

**Decisions taken during reconcile (user, 2026-12-07):**
- D1: HIR types are named `Hir*`.
- D2: M8 builds the `posix` and `c11` thread bindings against M9.0's ABI-1 header. M9 keeps `single` and the task/scope runtime.
- D3: msun is rejected as the math source.
- D4: `book/examples/ch-11/actor_channel.sc` is rewritten to run on `single` (M9 G0).
- D5: M1 recovers from syntax errors and reports every one.
- D6: the Q-row tag is `// q:`.

**Open, needs the user:**
- Math source (M8 task c00). Candidates are musl libm (MIT), CORE-MATH (MIT) and an own implementation. Vendoring (c03) waits for your approval.
- The spec questions listed at the end of each plan. They are logged into `compiler/docs/spec-issues.md` when the stage runs. The ones with the most impact:
  - `spec/examples/map.sc` does not type-check as written (M4).
  - `spec/examples/json_rpc.sc:45` may be an E010 (M10).
  - E301 has two meanings, and about 15 compile errors have no code (M3).
  - The `ScDyn` layout is too small (M10).
  - §14.4 gives two different trap message formats (M0, M6).
