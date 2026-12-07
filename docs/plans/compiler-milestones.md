# SafeC compiler: milestone plans index

Status: draft (reconciled 2026-12-07; review R1 applied)
Parent: `docs/plans/safec-compiler.md` (milestones M0–M10)
Done: `docs/plans/compiler-base.md` (M0 base slice: arena, intern, srcmap, diag; commit 96188d7)
Reviews: `docs/plans/review/` (R1 index/M0/M1 applied; R2 M2–M3, R3 M4–M5, R4 M6–M8, R5 M7/M9/M10 pending)

## 1. How to use

Each milestone has one plan. A plan is split into **stages**. A stage is one `/execute` run: 10–40 small tasks in batches (`[scaffold]`, `[code-N]`, `[test]`, `[review]`) that end with `make -C compiler test` green, merged as one unit. Run a stage only when every stage in its "Needs" column (§3) is merged. Stages in the same wave (§4) can run at the same time, each with its own worker pool and integration worktree.

## 2. Plans

| Milestone | Plan | Stages | Tasks | Widest batch |
|---|---|---|---|---|
| M0 scaffold (rest) | `compiler-m0-scaffold.md` | 3 | 52 | 10 |
| M1 front end | `compiler-m1-front-end.md` | 3 | 108 | 18 |
| M2 resolve, modules, CT | `compiler-m2-resolve-modules-ct.md` | 7 | 200 | 16 |
| M3 core types | `compiler-m3-core-types.md` | 5 | 120 | 16 |
| M4 generics, requirements | `compiler-m4-generics-requirements.md` | 5 | 108 | 12 |
| M5 SIR, borrow checker | `compiler-m5-sir-borrowck.md` | 5 | 142 | 18 |
| M6 emission, build, runtime | `compiler-m6-emit-build.md` | 9 | 231 | 22 |
| M7 proofs, judge | `compiler-m7-proofs.md` | 5 | 164 | 21 |
| M8 linking, bindings | `compiler-m8-link-bindings.md` | 9 | 251 | 26 |
| M9 concurrency | `compiler-m9-concurrency.md` | 7 | 131 | 15 |
| M10 dyn, `safec test`, conformance | `compiler-m10-dyn-test-conformance.md` | 8 | 211 | 25 |
| **Total** | | **66** | **1718** | |

Task counts are the rows of each plan's task tables (M10's own totals table says 211).

## 3. Stage prerequisites

"Needs" lists the exact stages that must be merged before the stage starts. A whole milestone named by a plan ("needs M3") is written as its last stage (M3e). "Early start" lists what a plan allows before all needs are merged; the waves in §4 ignore early starts.

| Stage | Content | Needs | Early start |
|---|---|---|---|
| M0a | Makefile (`-include mk/*.mk`), `tests/run.sh`, qcheck, CI, docs | — | |
| M0b | `vec`/`map`/`hash`/`json`/`strbuf`, `codes.h`, lint table, diag notes/fix/lint | — | |
| M0c | `safec` driver: options, `cmds.c` command table, pipeline Stage table, session | M0a, M0b | |
| M1a | lexer, AST, dump, `scparse`, `parse` stage | M0a, M0b, M0c | all tasks except A06, A31, A47, A48 need only M0a, M0b |
| M1b | parser (area files), error recovery | M1a | |
| M1c | grammar conformance, prototype suite port | M1b | scaffold and code-1 (test authoring) beside M1b |
| M2a | HIR and sema headers, tcfg, hygiene table | M0c, M1a | |
| M2b | resolver, scopes, prelude skeleton, modules, CLI rows | M2a, M1b | |
| M2f | cinclude | M2a | |
| M2c | `.sci` write/read, staleness, `compile` command | M2b | |
| M2d | CT interpreter core | M2b | |
| M2e | quote, splice, hygiene, meta, embed, layout | M2d | layout through a stub until M6a |
| M2g | integration, m4 port | M2c, M2e, M2f | |
| M3a | types, inference, traits, exhaustiveness (no HIR) | M0a, M0b | |
| M3b | typer spine | M3a, M2g | the plan says "M2 merged"; it uses M2b (HIR, resolver, prelude, CLI), M2c (imported units) and M2d (`ct_eval_u64`), see §4 note |
| M3c / M3d | patterns, match, closures / sugar, methods, level-0 satisfactions | M3b | |
| M3e | close-out | M3c, M3d | |
| M4a | requirement core (type level) | M0a, M0b, M3a | |
| M4p | prelude sources (edits M2's `core.sc`) | M0a, M2b | |
| M4b | HIR integration, conformance | M4a, M4p, M2g, M3e | |
| M4c | trait objects | M4a | |
| M4d | prelude gate, stubs, `map.sc` | M4b, M4c, M4p | |
| M5a | SIR, builder, dump | M2g, M3e, M4d | |
| M5b / M5c / M5d | ownership and drops / regions / closures, unsafe, Send/Sync, facts | M5a | |
| M5e | borrow-check integration, ported tests | M5b, M5c, M5d | |
| M6a | target config, layout, C compiler driver | M0c, M2a (`tcfg.h`) | |
| M6r1 | libsafec core headers, trap, platform, `mem*`, minimal `single` | M0a, M0b | |
| M6b | mangling, C names, writer, helpers | M6a | |
| M6r2 | `posix`/`stdc` OS bindings | M6r1 | |
| M6d1 | `.sci` data, build plan, link, `sc_program_init`, CLI | M6a, M6r1, M2c | |
| M6c1 | mono, C types, SIR emission | M3e, M4d, M5e, M6a, M6b, M6d1 | scaffold task c01 once the M3 and M5 headers are merged |
| M6c2 | intrinsics, drop glue, closures, vtables, requires, `main` | M6c1 | |
| M6d2 | unit pipeline, `@sats`/`@inline`, summaries | M6c1, M4d | |
| M6e | conformance (`cat`, sanitizer matrix) | M6c2, M6d2, M6r2 | |
| M7a | core IR, core-file format, elaboration | M2g, M3e, M4d | |
| M7b / M7c | evaluator, `by test`, report, gate / normaliser, proof checker | M7a | |
| M7d | `judge` (does not read `src/proof`) | M7a | after M7a tasks a06 and a09 |
| M7e | contracts, sat laws, C.3a, core file, judge in loop | M7b, M7c, M7d, M5e, M6e | |
| M8a | `mk/rt_*.mk`, GC adapter, family headers, `none` stubs | M6r1 | |
| M8b | `posix` + `c11` thread bindings | M8a, M9.0 | after M8a's scaffold batch |
| M8c | math source selection (user gate), vendoring, f64 | M8a | after M8a's scaffold; c03 only after the user approves c00 |
| M8d / M8e | math f32 / exact operations | M8c | |
| M8f | C compiler identity, FP flags, E409, presets | M6d1, M2c | |
| M8g | capabilities on M6's summaries, `@defs`, E214 | M2g, M4d, M5e, M6d2 | |
| M8h | linked set, coherence, program init, multi-unit | M8f, M8g, M8a–M8e | code after M8f and M8g; only the end-to-end tests need M8a–M8e |
| M8i | freestanding preset, E214 suite, docs | M8h | |
| M9.0 | contracts: completes `safec_thread.h` (ABI-1) | M0a, M0b, M6r1 | |
| M9a | typing | M9.0, M3e | |
| M9b | SIR and checks | M9.0, M5e | |
| M9c | lowering | M9.0, M6c1 | |
| M9d / M9f | runtime `single` / `std/atomic.sc`, `std/sync.sc` | M9.0 | |
| M9g | integration, ch-11 end to end | M9a–M9d, M9f, M8b, M8f, M8h | |
| M10a | Dyn/JSON C runtime | M0a, M0b | |
| M10b | `std/dyn.sc`, `std/json.sc`, `json.lit` | M10a, M2g, M4d, M6e | code needs only M10a; the tests need M2, M4, M6 |
| M10c | dynamic-file desugaring (DynHooks) | M10b, M3e, M8i | |
| M10d | `safec test` runner, `std/test`, `std/assert` | M1c, M2g, M6e, M8i | |
| M10e | Q-row extras, `echeck`, examples runner, `testmode` mode | M0a, M0b, M0c | |
| M10f | Annex A row tests, part 1 | M10e, M1c, M2g, M3e, M4d, M5e, M6e, M7e, M8i, M9g | |
| M10g | Annex A row tests, part 2 | as M10f, plus M10b, M10c, M10d | only task G18 needs M10b–M10d |
| M10h | examples manifests, final gate | M10a–M10g | library plan for `requires: std/x` examples |

## 4. Waves

Computed from the "Needs" column: a stage's wave is one more than the latest wave of its needs, so every need is merged by the end of the previous wave. Early starts from §3 can pull a stage one wave forward.

| Wave | Stages |
|---|---|
| 1 | M0a, M0b |
| 2 | M0c, M3a, M6r1, M10a |
| 3 | M1a, M4a, M6r2, M8a, M9.0, M10e |
| 4 | M1b, M2a, M4c, M8b, M8c, M9d, M9f |
| 5 | M1c, M2b, M2f, M6a, M8d, M8e |
| 6 | M2c, M2d, M4p, M6b |
| 7 | M2e, M6d1 |
| 8 | M2g, M8f |
| 9 | M3b |
| 10 | M3c, M3d |
| 11 | M3e |
| 12 | M4b, M9a |
| 13 | M4d |
| 14 | M5a, M7a |
| 15 | M5b, M5c, M5d, M7b, M7c, M7d |
| 16 | M5e |
| 17 | M6c1, M9b |
| 18 | M6c2, M6d2, M9c |
| 19 | M6e, M8g |
| 20 | M7e, M8h, M10b |
| 21 | M8i, M9g |
| 22 | M10c, M10d, M10f |
| 23 | M10g |
| 24 | M10h |

**Critical path:** M0a → M0c → M1a → M2a → M2b → M2d → M2e → M2g → M3b → M3c → M3e → M4b → M4d → M5a → M5b/c/d → M5e → M6c1 → M6d2 → M8g → M8h → M8i → M10c → M10g → M10h. M1a and M1b feed M2a and M2b in parallel (M1a → {M1b, M2a} → M2b).

**Shortening the path.** The stretch M2g → M3b → M3e → M4b → M4d → M5a is the longest serial part. If review R2 confirms that M3b needs only M2c and M2d (§3 note), M3b moves to wave 7 and the core path shortens by two waves. M4b and M5a name "M2, M3, M4" as whole milestones; reviews R2/R3 may narrow them too.

## 5. Interface ownership

| Header / file | Owner | Notes |
|---|---|---|
| `src/base/*` (arena, intern, srcmap, diag, vec, map, hash+SHA-256, json writer, strbuf, lint, `codes.h`) | M0 | `codes.h`: `E_nnn` for all 108 codes of §15.2; no other milestone defines code numbers. M5 adds the `unreachable_code` lint row |
| `src/driver/main.c`, `options.[ch]`, `pipeline.[ch]`, `session.[ch]`, `cmds.[ch]` (command table), `inject.[ch]`, `version.h` | M0c | later milestones add rows only (rule 5); nobody edits `main.c` after M0c |
| `compiler/Makefile`, `mk/README`, `tests/run.sh`, `tests/lib/*`, `tests/qcheck.sh`, `tests/runner/`, `ci.sh`, `compiler/docs/{architecture,testing,spec-issues}.md` | M0 | `tests/lib/mode.sh` gets new modes from one task per milestone |
| `src/syntax/` (`tok.h`, `lexer.h`, `ast.h` incl. `ast_splice_subst`, `parser.h`, `parser_state.h`, `lit.h`), `src/driver/stage_parse.[ch]`, `tools/scparse.c` | M1 | |
| `src/sema/hir.h` (`HirDef`/`HirItem`, `HirExpr` `HX_*`, `HirTy`, `HirPat`, `HirStmt`, `HirBlock`, `HirUnit`, `HirLocal`), `sema.h`, `resolve.h`, `scope.h`, `modules.h`, `interface.h`, `cinclude.h`, `cdecl.h`, `prelude.h`, `tcfg.h` (`TargetCfg`, config hash), `fsutil.h`, `proc.h`, `ast_view.h`, `diag_codes.h` (message helpers) | M2 | |
| `src/ct/` (`value.h`, `ct.h`, `hyg.h`), `src/driver/cmd_check.c`, `cmd_compile.c` | M2 | rows in M0c's `cmds.c` |
| `src/sema/types.h`, `infer.h`, `traits.h`, `pat.h`, `typer.h` (SatHost, weak M4 hooks, DynHooks, `tc_register_ext`, `LayoutTypeOps`) | M3 | kind ranges: HIR < 0x100 ≤ M3 core < 0x200 (`HK_EXT_BASE`) ≤ M9/M10 kinds |
| `src/sema/reqs.h`, `generics.h`, `tyops.h`, `dynobj.h` | M4 | |
| `src/sir/sir.h` (`SirBody`, `ST_*`, `SirTerm` `cond`/`cond_whole`, `RV_*`, `PJ_*`), `sirbuild.h` (`bld_scope_pre_exit`) | M5 | |
| `src/check/check.h` (`sendsync_is_send/sync`, `check_register_gen_hooks`), `facts.h` (`BodyFacts`, `FactEvent`) | M5 | |
| `src/lower/*.h` (`emit.h`, `mono.h`, `mangle.h`, …), `src/driver/target.h`, `ccdrv.h`, `build.h`, `link.h`, `sumry.h`, `unit_pipe.c`, `cmd_build.c`, `cmd_link.c` | M6 | `unit_pipe.c` is M7's one edit point |
| `runtime/include/safec_{base,platform,trap,os,gc,math,thread}.h`, `mk/runtime.mk` | M6 | `safec_thread.h` completed by M9.0; GC and math implemented by M8 |
| `src/proof/*.h`, `judge/`, `compiler/docs/core-format.md` | M7 | |
| `src/caps/`, `src/link/`, `src/driver/{ccid,fpflags,bindtab,ldmsg}.h`, `runtime/thread/{posix,c11}`, math implementation, `mk/rt_*.mk` | M8 | `SAFEC_CFLAGS` / `--cc-flag` |
| `src/{sema,sir,check,lower}/conc*`, `runtime/thread/single`, `std/atomic.sc`, `std/sync.sc` | M9 | |
| `src/dyn/`, `src/testmode/`, `runtime/include/safec_{dyn,json,test}.h`, `std/{dyn,json,test,assert}.sc` | M10 | `test` row in `cmds.c` |
| `prelude/core.sc` | M2 skeleton, M4 completes | |
| `prelude/{reqs,builtins,ints,floats,cmp,index,laws}.sc` | M4 | M7 adds proofs/modes to `laws.sc` |

**`.sci` sections:** `@config`, `@decls` (M2); `@sats`, `@inline` (M4); `@laws` (M7); `@fnsum` (M6 data, M8 capability bits); `@defs` (M8). New sections only through `iface_register_kind`; unknown sections are preserved.

## 6. Rules for every plan

1. **Build layout** (M0 Interfaces, "Build layout contract"):
   - Only M0 edits `compiler/Makefile`. Two archives exist, both by wildcard: `$(B)/libbase.a` from `src/base/*.c` and `$(B)/libcomp.a` from every other `src/*/*.c` except `src/driver/main.c`. No milestone builds another archive from `src/`.
   - `CFLAGS` adds `-Isrc -Isrc/base` only. A header includes its own directory's headers by bare name and other directories as `"dir/x.h"`; base headers by bare name.
   - Unit tests `tests/unit/test_X.c` build to `$(B)/unit/test_X`; run one with `make -C compiler test-unit ONLY=test_X`.
   - An area adds `mk/<area>.mk`: it may add rules and append to `ALL_TARGETS` and `TEST_TARGETS`, using `B`, `CC`, `CFLAGS`, `LDFLAGS`, `LIBCOMP`, `LIBBASE`, `SAFEC_REPO`. It never builds objects from `src/` (runtime fragments `mk/runtime.mk`, `mk/rt_*.mk` build `runtime/` archives).
2. **Tests:** one runner, M0's `tests/run.sh`. Runner directives: `expect`, `warn`, `run`, `args`, `stdin`, `exit`, `trap`, `timeout`, `flags`, `mode`, `dump`, `skip`, `xfail`, `requires`, `files`, `bindings`, `q`. A mode may read **mode-specific keys**, declared in `docs/testing.md` by the task that adds the mode (M7 `proof` reads `// proof:` and `// report:`). `make qcheck` warns about any other key (a typo such as `// opts:` is caught; the key is `// flags:`). A milestone adds areas with a `mode` file; new modes come from **one designated task per milestone** editing `tests/lib/mode.sh` (M1 `parse`; M2 `check`, `script`; M6 `compile`, `run`; M7 `proof`, `judge`; M10 `testmode`).
3. **Annex A rows:** tests name rows with `// q: Qnnn`. There are 184 rows (Q1–Q186 without Q14–Q17 and Q159, plus Q-P1..Q-P3). Each milestone's one designated task writes `tests/qrows.d/<milestone>.txt` with `Qn due Mk` for the rows it commits to cover and `Qn n/a REASON` waivers. A row is due at the earliest milestone that declares it, else at M10. `tests/qrows.txt` holds only global `n/a` waivers. Each milestone ends with `make qcheck STRICT=1 DUE=Mk`.
4. **Spec issues:** one designated task per stage edits `compiler/docs/spec-issues.md`. Each plan's Open questions feed it.
5. **Driver:** one designated scaffold task per milestone edits `options.h` (its marked section of `Options`), `options.c` (`OptRow` rows, `opt_set_bool`/`opt_set_str`), `pipeline.c` (Stage rows) and `cmds.c` (`Cmd` rows; command code goes in the milestone's own `cmd_X.c`). Nobody edits `main.c` after M0c.
6. **Diagnostics:** codes come from `base/codes.h`. Notes are attached only with `diag_note` (never a separate `SEV_NOTE` `diag_add`); a note with no primary attaches to the last diagnostic. Lints use `diag_lint`. Human form on stderr, NDJSON on stdout with `--json`; exit 0/1/2.
7. **Names:** use the owner's Interfaces section (see §5). A consuming plan's first scaffold task binds any name the plan still guesses.
8. **Cross-milestone edits:** a file owned by another milestone is edited by one dedicated task, named in the plan. Such stages must not run at the same time as the owner's stage that writes the file.

## 7. Decisions and open items

**Decisions taken during reconcile (user, 2026-12-07):**
- D1: HIR types are named `Hir*`.
- D2: M8 builds the `posix` and `c11` thread bindings against M9.0's ABI-1 header. M9 keeps `single` and the task/scope runtime.
- D3: msun is rejected as the math source.
- D4: `book/examples/ch-11/actor_channel.sc` is rewritten to run on `single` (M9 G0).
- D5: M1 recovers from syntax errors and reports every one.
- D6: the Q-row tag is `// q:`.

**Decisions from review R1 (user, 2026-12-07):**
- R1-D1: 39 reserved words (spec §1.4; M1 asserts the count).
- R1-D2: the prototype grammar suite "passes unchanged" allows rewriting retired forms and turning the 104 `unsup_*` cases into `ok_` parse tests, with goldens regenerated once.
- R1-D3: the parser accepts `test <expr> block` and local test items; M2 reports E212/E213.
- R1-D4: a lint's JSON record has `"code":null` and `"lint":"NAME"`.
- R1-D5: human diagnostics on stderr, NDJSON on stdout, exit 0/1/2.
- R1-D6: a leading BOM is skipped and not counted in columns; a stray `$` is E103.
- R1-D7: `diverges` on a `fn @` or on a requirement operation is E114.
- R1-D8: due map in `tests/qrows.d/<milestone>.txt` (rule 3).

**Open, needs the user:**
- Math source (M8 task c00). Candidates are musl libm (MIT), CORE-MATH (MIT) and an own implementation. Vendoring (c03) waits for your approval.
- The parent plan's Testing strategy (`safec-compiler.md`) still describes a hand-edited `tests/qrows.txt`; it should be updated to rule 3.
- Reviews R2–R5 are not yet applied.
- The spec questions listed at the end of each plan. They are logged into `compiler/docs/spec-issues.md` when the stage runs. The ones with the most impact:
  - `spec/examples/map.sc` does not type-check as written (M4).
  - `spec/examples/json_rpc.sc:45` may be an E010 (M10).
  - E301 has two meanings, and about 15 compile errors have no code (M3).
  - The `ScDyn` layout is too small (M10).
  - §14.4 gives two different trap message formats (M0, M6).
