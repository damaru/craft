# SafeC compiler: milestone plans index

Status: draft (reconciled 2026-12-07; reviews R1–R5 applied)
Parent: `docs/plans/safec-compiler.md` (milestones M0–M10)
Done: `docs/plans/compiler-base.md` (M0 base slice: arena, intern, srcmap, diag; commit 96188d7)
Reviews: `docs/plans/review/` R1–R5, all applied. Spec changes they caused: `docs/plans/review/spec-changes.md` (Annex A rows Q187–Q198). The seven proposals of `spec/proposals/` dated 2026-12-07 are adopted and applied (Q199–Q205, codes E323–E332, E410).

## 1. How to use

Each milestone has one plan. A plan is split into **stages**. A stage is one `/execute` run: 10–40 small tasks in batches (`[scaffold]`, `[code-N]`, `[test]`, `[review]`) that end with `make -C compiler test` green, merged as one unit. Run a stage only when every stage in its "Needs" column (§3) is merged. Stages in the same wave (§4) can run at the same time, each with its own worker pool and integration worktree.

## 2. Plans

| Milestone | Plan | Stages | Tasks | Widest batch |
|---|---|---|---|---|
| M0 scaffold (rest) | `compiler-m0-scaffold.md` | 3 | 52 | 10 |
| M1 front end | `compiler-m1-front-end.md` | 3 | 109 | 19 |
| M2 resolve, modules, CT | `compiler-m2-resolve-modules-ct.md` | 7 | 210 | 21 |
| M3 core types | `compiler-m3-core-types.md` | 5 | 134 | 17 |
| M4 generics, requirements | `compiler-m4-generics-requirements.md` | 5 | 110 | 13 |
| M5 SIR, borrow checker | `compiler-m5-sir-borrowck.md` | 5 | 144 | 20 |
| M6 emission, build, runtime | `compiler-m6-emit-build.md` | 9 | 243 | 26 |
| M7 proofs, judge | `compiler-m7-proofs.md` | 5 | 166 | 21 |
| M8 linking, bindings | `compiler-m8-link-bindings.md` | 9 | 172 | 23 |
| M9 concurrency | `compiler-m9-concurrency.md` | 7 | 118 | 17 |
| M10 dyn, `safec test`, conformance | `compiler-m10-dyn-test-conformance.md` | 8 | 201 | 25 |
| **Total** | | **66** | **1659** | |

## 3. Stage prerequisites

"Needs" lists the exact stages that must be merged before the stage starts, as each plan states them. "Early start" lists what a plan allows before all needs are merged; the waves in §4 ignore early starts.

| Stage | Content | Needs | Early start |
|---|---|---|---|
| M0a | Makefile (`-include mk/*.mk`, object naming), `tests/run.sh`, qcheck, CI, docs | — | |
| M0b | `vec`/`map`/`hash`/`json`/`strbuf`, `codes.h`, lint table, diag notes/fix/lint | — | |
| M0c | `safec` driver: options, `cmds.c` command table, pipeline Stage table, session | M0a, M0b | |
| M1a | lexer, AST, dump, `scparse`, `parse` stage | M0a, M0b, M0c | all tasks except A06, A31, A47, A48 need only M0a, M0b |
| M1b | parser (area files), error recovery | M1a | |
| M1c | grammar conformance, prototype suite port | M1b | scaffold and code-1 (test authoring) beside M1b |
| M2a | HIR and sema headers, `tcfg.h`, hygiene table | M0a, M0b, M0c, M1c | |
| M2b | resolver, scopes, prelude skeleton, modules, driver rows | M2a | |
| M2f | cinclude (through M6's C compiler probe) | M2a, M6a | |
| M2c | `.sci` write/read, section registry, staleness | M2b, M6a | |
| M2d | CT interpreter core, constant folding (Q119, Q179) | M2b | |
| M2e | quote, splice, hygiene, meta, embed, layout via `layout_type` | M2d, M3a, M6a | |
| M2g | integration, m4 port | M2c, M2e, M2f | |
| M3a | types, inference, traits, exhaustiveness (no HIR) | M0a, M0b | |
| M3b | typer spine | M3a, M2d | |
| M3c | patterns, match, closures | M3b, M2c | |
| M3d | sugar, methods, level-0 satisfactions | M3b | |
| M3e | close-out, `print.sc` | M3c, M3d, M2e | |
| M4a | requirement core (type level) | M0a, M0b, M3a | |
| M4p | prelude sources, `laws.tab` generator (edits M2's `core.sc`) | M0c, M1c, M2b | |
| M4b | HIR integration, `@sats`/`@inline`, conformance | M4a, M4p, M2g, M3d | |
| M4c | trait objects | M4a | |
| M4d | prelude gate, stubs, `map.sc` | M4b, M4c, M4p | |
| M5a | SIR, intrinsic table, builder, dump | M0c, M3e, M4b | |
| M5b / M5c / M5d | ownership and drops / regions / closures, unsafe, Send/Sync, facts | M5a | |
| M5e | borrow-check integration, ported tests | M5b, M5c, M5d, M4c, M4d | |
| M6a | target config, layout, C compiler probe, driver options | M0a, M0b, M0c, M2a, M3a | |
| M6r1 | libsafec core headers, trap, platform, `mem*`, minimal `single` | M0a, M0b | |
| M6b | mangling, C names, writer, helpers | M6a | |
| M6r2 | `posix`/`stdc` OS bindings | M6r1 | |
| M6d1 | `@fnsum`/`@layout`/`@cexports`, build plan, link, link-check table, `sc_program_init`, CLI | M6a, M6b, M6r1, M2c | |
| M6c1 | mono (with requirement dispatch), C types, SIR emission | M3e, M4d, M5e, M6a, M6b, M6d1 | scaffold task c01 once the M3 and M5 headers are merged |
| M6c2 | intrinsics, drop glue, closures, vtables, requires, `main`, pragmas, `asm`, `std/setjmp` | M6c1 | |
| M6d2 | unit pipeline and hooks, summaries | M6c1, M4d | |
| M6e | conformance (`cat`, sanitizer matrix) | M6c2, M6d2, M6r2 | |
| M7a | core IR, core-file format, elaboration | M0c, M2g, M3e, M4d, M6a | |
| M7b / M7c | evaluator, `by test`, report, gate / normaliser, proof checker | M7a | |
| M7d | `judge` (does not read `src/proof`) | M7a | after M7a tasks a06, a07, a09 |
| M7e | contracts, sat laws, C.3a, core file, judge in loop, link checks 3 and 5 | M7a, M7b, M7c, M7d, M5e, M6e | |
| M8a | runtime fragments, GC adapter, `none` stubs | M6r1 | |
| M8b | `posix` + `c11` thread bindings | M8a, M9.0 | after M8a's scaffold batch |
| M8c | CORE-MATH vendoring, exact operations | M8a, M6r1 | after M8a's scaffold batch |
| M8d / M8e | CORE-MATH function families, f64 and f32 | M8c | |
| M8f | binding options, target caps, presets edits | M0c, M2a, M6a, M6d1 | |
| M8g | capability bits on M6's summaries, `gcuse.c`, E214 | M8f, M3e, M4d, M5e, M6c2, M6d2 | |
| M8h | link-time coherence, pairing checks, report, multi-unit | M8g, M8a, M8b, M8c, M8d, M8e | |
| M8i | freestanding preset, E214 suite, docs | M8h, M6e | |
| M9.0 | runtime contracts: completes `safec_thread.h` (ABI-1), `mk/rt_thread_single.mk`, `ring`/`util` | M0a, M0b, M6r1 | |
| M9a | typing (+ `src/sema/conc.h`, `conc_plugin`, `pipeline.c` row) | M9.0, M3e, M4d | |
| M9b | SIR builders, E318 pass (+ `conc_sir.h`, `conc_check.h`) | M9.0, M9a, M5e | |
| M9c | lowering through `intrin_register_emit` (+ `src/lower/conc.h`, `test_conc_headers`) | M9.0, M9a, M9b, M6c2 | |
| M9d | `single` runtime | M9.0 | |
| M9f | `std/atomic.sc`, `std/sync.sc` | M9.0, M2g, M3e, M4d, M6c2 | |
| M9g | integration, ch-11 end to end | M9a, M9b, M9c, M9d, M9f, M8b, M8h | task G18 (removes M7's `xfail` and M5's `tests/borrow/*.pending` skips) also needs M7e |
| M10a | Dyn/JSON C runtime | M0a, M0b, M6r1 | |
| M10b | `std/dyn.sc`, `std/json.sc` (`json.lit` as `fn @`) | M10a, M2g, M3e, M4d, M5e, M6e, M8a | |
| M10c | dynamic-file desugaring (DynHooks), link step edit | M10b, M8h, M8i | |
| M10d | `safec test` runner, `std/test.sc` | M10b, M6e, M7e, M8i | |
| M10e | Q-row extras, `echeck`, examples runner, `testmode` mode | M0a, M0b, M0c, M1a | |
| M10f | Annex A row tests, part 1 | M10e, M1c, M2g, M3e, M4d, M5e, M6e, M7e, M8i, M9g | |
| M10g | Annex A row tests, part 2 | as M10f, plus M10b, M10c, M10d | only G18 (M10b–M10d) and G21 (M10b) need M10b–M10d |
| M10h | examples manifests, final gate | M10a–M10g | examples with `needs:` go to `tests/examples/DEFERRED` |

## 4. Waves

Computed from the "Needs" column: a stage's wave is one more than the latest wave of its needs, so every need is merged by the end of the previous wave (checked by script: no violations). Early starts from §3 can pull a stage forward.

| Wave | Stages |
|---|---|
| 1 | M0a, M0b |
| 2 | M0c, M3a, M6r1 |
| 3 | M1a, M4a, M6r2, M8a, M9.0, M10a |
| 4 | M1b, M4c, M8b, M8c, M9d, M10e |
| 5 | M1c, M8d, M8e |
| 6 | M2a |
| 7 | M2b, M6a |
| 8 | M2c, M2d, M2f, M4p, M6b |
| 9 | M2e, M3b, M6d1 |
| 10 | M2g, M3c, M3d, M8f |
| 11 | M3e, M4b |
| 12 | M4d, M5a |
| 13 | M5b, M5c, M5d, M7a, M9a |
| 14 | M5e, M7b, M7c, M7d |
| 15 | M6c1, M9b |
| 16 | M6c2, M6d2 |
| 17 | M6e, M8g, M9c, M9f |
| 18 | M7e, M8h, M10b |
| 19 | M8i, M9g |
| 20 | M10c, M10d, M10f |
| 21 | M10g |
| 22 | M10h |

**Critical path (22 waves):** M0a/M0b → M0c → M1a → M1b → M1c → M2a → M2b → M2d → M3b → M3d → M4b → M5a → M5b/c/d → M5e → M6c1 → M6c2/M6d2 → M8g → M8h → M8i → M10c/M10d/M10f → M10g → M10h. M2a now waits for all of M1 (M1c), and M3b needs only M2d (not M2g), which moved the M3 stages two waves earlier than the R1 index.

## 5. Interface ownership

| Header / file | Owner | Notes |
|---|---|---|
| `src/base/*` (arena, intern, srcmap, diag, vec, map, hash+SHA-256, json writer, strbuf, lint, `codes.h`) | M0 | `codes.h`: `E_nnn` for every code; no other milestone defines code numbers. M5 adds the `unreachable_code` lint row |
| `src/driver/main.c`, `options.[ch]`, `pipeline.[ch]`, `session.[ch]`, `cmds.[ch]` (command table), `inject.[ch]`, `version.h` | M0c | later milestones add rows only (rule 5) |
| `compiler/Makefile`, `mk/README`, `tests/run.sh`, `tests/lib/*`, `tests/qcheck.sh`, `tests/runner/`, `ci.sh`, `compiler/docs/{architecture,testing,spec-issues}.md` | M0 | `tests/lib/mode.sh` gets new modes from one task per milestone |
| `src/syntax/` (`tok.h`, `lexer.h`, `ast.h` incl. `ast_splice_subst`, `NK_TEST`, `NF_DYNAMIC`, `NK_DYN_LIST/MAP`, `parser.h`, `lit.h`), `src/driver/stage_parse.[ch]`, `tools/scparse.c` | M1 | |
| `src/sema/hir.h` (`HirDef`/`HirItem`, `HirExpr` `HX_*` incl. `HirArm`, `HirCapture`, `HirLit`, `ext`/`flags2` slots, `HK_M3_BASE`, `HK_EXT_BASE`), `sema.h` (`SemaPlugin`, `sema_set_hooks`), `resolve.h`, `scope.h`, `modules.h`, `interface.h` (`iface_register_kind`, `iface_config_hash`), `cinclude.h`, `prelude.h` (`wk_get`), `tcfg.h` (`TargetCfg`), `diag_codes.h` (message helpers) | M2 | M6 and M8 add `TargetCfg` fields by editing `tcfg.h` |
| `src/ct/` (`value.h`, `ct.h`, `ct_api`, `hyg.h`), `src/driver/cmd_sema.[ch]` | M2 | rows in M0c's `cmds.c` |
| `src/sema/types.h` (`ConstKind`, `ParamOracle`), `infer.h` (`InferOrigin`), `traits.h`, `pat.h`, `typer.h` (`SatHost`, `TcGenHooks`/`tc_set_gen_hooks`, `DynHooks`/`tc_set_dyn_hooks`, `tc_register_ext`, `tc_register_other`, `tc_set_const_ctor`, `hir_dump_register_ext`), `layout_ops.h` (`LayoutTypeOps`), `hir_core.h` | M3 | kind ranges: M2 < 0x100 ≤ M3 core < 0x200 = `HK_EXT_BASE`; M9 uses `+0..15`, M10 `+16..31` |
| `src/sema/reqs.h` (`SatPair`, `Sat.clauses`), `generics.h` (`gen_ctx`, `gen_set_hooks`, `gen_dyn_obligations`), `tyops.h`, `dynobj.h`, `gen_hir.h`; `tools/laws.tab`, `gen_laws.sh` | M4 | |
| `src/sir/sir.h` (`SirUnit`, closed kinds with `S*`-prefixed enums), `intrin.h`/`intrin.def` (incl. `IN_SCOPE_*`, `IN_TASK_*`, `IN_SELECT`, `IN_ASM`), `sirbuild.h` (`bld_scope_pre_exit`, `bld_register_ext`), `src/check/check.h` (`sendsync_is_send/sync`, `check_register_pass`), `facts.h` (`BodyFacts`, `FactEvent`) | M5 | elision and alpha-equality of signatures are M5's only |
| `src/lower/*.h` (`emit.h`, `mono.h`, `mangle.h`, `intrin_register_emit`, `lower_set_main_emitter`, `lower_register_const_init`, …), `src/driver/` build mechanisms (`ccdrv`, target, presets, link set, `link_checks.c` with `lchk_*` slots, `ldmsg.c`, `unit_pipe_hook`, `sumry.h`, `cmd_build`, `cmd_link`, `cmd_test.c` stub) | M6 | M7e fills `lchk_proofdeps.c`/`lchk_gate.c`; M8 edits listed files with one task each |
| `runtime/include/safec_{base,platform,trap,os,gc,math,thread}.h`, `mk/runtime.mk` (`sc_rt_archive`), `runtime/os/{posix,stdc}`, `std/setjmp.sc` | M6 | `safec_thread.h` completed by M9.0; GC and math implemented by M8 |
| `src/proof/*.h`, `judge/`, `compiler/docs/core-format.md` | M7 | |
| `src/caps/` (`capmap`, `gcuse.c`), `runtime/thread/{posix,c11}`, `runtime/thread/common/{tcb,impl,prim}`, `runtime/math/` (CORE-MATH), GC adapter, `mk/rt_*.mk` (except `rt_thread_single`, `rt_dyn`) | M8 | |
| `src/{sema,sir,check,lower}/conc*`, `runtime/thread/single`, `runtime/thread/common/{ring,util}`, `mk/rt_thread_single.mk`, `std/atomic.sc`, `std/sync.sc` | M9 | |
| `src/dyn/`, `src/testmode/`, `runtime/include/safec_{dyn,json,test}.h`, `mk/rt_dyn.mk`, `std/{dyn,json,test}.sc` | M10 | |
| `prelude/core.sc` | M2 skeleton, M4 completes | |
| `prelude/{reqs,builtins,ints,floats,cmp,index}.sc`; `prelude/laws.sc` (generated from `tools/laws.tab`) | M4 | M7 edits only `laws.tab` |

**`.sci` sections:** `@config`, `@decls` (M2); `@sats`, `@inline` (M4); `@laws` (M7); `@fnsum` (M6 data, M8 capability bits), `@layout`, `@cexports` (M6); `@dyn` (M10). New sections only through `iface_register_kind`; unknown sections are preserved; an unknown `.sci` version is stale.

## 6. Rules for every plan

1. **Build layout** (M0 Interfaces, "Build layout contract"):
   - Only M0 edits `compiler/Makefile`. Two archives exist, both by wildcard: `$(B)/libbase.a` from `src/base/*.c` and `$(B)/libcomp.a` from every other `src/*/*.c` except `src/driver/main.c`. No milestone builds another archive from `src/`.
   - Objects go to `$(B)/obj/<dir>/<name>.o` and are archived as `<dir>__<name>.o`, so a `.c` basename may repeat across `src/` directories.
   - `CFLAGS` adds `-Isrc -Isrc/base` only. A header includes its own directory's headers by bare name and other directories as `"dir/x.h"`; base headers by bare name.
   - Unit tests `tests/unit/test_X.c` build to `$(B)/unit/test_X`; run one with `make -C compiler test-unit ONLY=test_X`.
   - An area adds `mk/<area>.mk`: it may add rules and append to `ALL_TARGETS` and `TEST_TARGETS`, using `B`, `CC`, `CFLAGS`, `LDFLAGS`, `LIBCOMP`, `LIBBASE`, `SAFEC_REPO`. It never builds objects from `src/`. Runtime fragments (`mk/runtime.mk`, `mk/rt_*.mk`) build `$(B)/rt/libsc_<family>_<binding>.a` with M6's `sc_rt_archive` macro and add `test-rt-<family>` targets to `TEST_TARGETS`; `make test-rt` runs all of them, and each takes `ONLY=`. Runtime tests live in `tests/runtime/`.
2. **Tests:** one runner, M0's `tests/run.sh`. Runner directives: `expect`, `warn`, `run`, `args`, `stdin`, `exit`, `trap`, `timeout`, `flags`, `mode`, `dump`, `skip`, `xfail`, `requires`, `files`, `bindings`, `q`. A mode may read **mode-specific keys**, declared in `docs/testing.md` by the task that adds the mode (M7 `proof` reads `// proof:` and `// report:`). `make qcheck` warns about any other key (a typo such as `// opts:` is caught; the key is `// flags:`). A milestone adds areas with a `mode` file; new modes come from **one designated task per milestone** editing `tests/lib/mode.sh` (M1 `parse`; M2 `check`, `script`; M3 `typeck`; M5 `borrowck`; M6 `compile`, `run`; M7 `proof`, `judge`; M10 `testmode`).
3. **Annex A rows:** tests name rows with `// q: Qnnn`. There are 203 rows: Q1–Q186 without Q14–Q17 and Q159, plus Q-P1..Q-P3, plus Q187–Q198 from the plan reviews (no plan declares those yet, so they default to M10 and M10g groups G19–G21 cover them), plus Q199–Q205 from the adopted proposals (due M3: Q199 Q200 Q202; M5: Q205; M6: Q201–Q204; audited by M10 G22). Each milestone's one designated task writes `tests/qrows.d/<milestone>.txt` with `Qn due Mk` for the rows it commits to cover and `Qn n/a REASON` waivers. A row is due at the earliest milestone that declares it, else at M10. `tests/qrows.txt` holds only global `n/a` waivers. Each milestone ends with `make qcheck STRICT=1 DUE=Mk`.
4. **Spec issues:** one designated task per stage edits `compiler/docs/spec-issues.md`. Each plan's Open questions feed it.
5. **Driver:** one designated scaffold task per milestone edits `options.h` (its marked section of `Options`), `options.c` (`OptRow` rows, `opt_set_bool`/`opt_set_str`), `pipeline.c` (Stage rows) and `cmds.c` (`Cmd` rows; command code goes in the milestone's own `cmd_X.c`). Nobody edits `main.c` after M0c. When two stages in the same wave touch disjoint marked sections/rows (Wave 7: M2b and M6a; Wave 13: M7a and M9a), integrate them sequentially under `git_lock`.
6. **Diagnostics:** codes come from `base/codes.h`. Notes are attached only with `diag_note` (never a separate `SEV_NOTE` `diag_add`); a note with no primary attaches to the last diagnostic. Lints use `diag_lint`. Human form on stderr, NDJSON on stdout with `--json`; exit 0/1/2.
7. **Names:** use the owner's Interfaces section (see §5). A consuming plan's first scaffold task binds any name the plan still guesses.
8. **Cross-milestone edits:** a file owned by another milestone is edited by one dedicated task, named in the plan. Such stages must not run at the same time as the owner's stage that writes the file.
9. **Registration, not weak symbols:** a milestone that extends another one's behaviour calls an explicit registration function the owner declares (`sema_set_hooks`, `tc_set_gen_hooks`, `gen_set_hooks`, `bld_register_ext`, `check_register_pass`, `intrin_register_emit`, `unit_pipe_hook`, `summary_set_leaf_fn`, …). No weak-symbol overrides in compiler `src/` (M8's runtime thread/GC pairing uses a Linux ELF weak reference strictly inside `runtime/thread/`).
10. **No edits of other milestones' sources** except the single designated tasks each plan names in its "Edits of other milestones' files" list (rule 8).

## 7. Decisions and open items

**Decisions taken during reconcile (user, 2026-12-07):** D1 HIR types are `Hir*`. D2 M8 builds `posix` and `c11` against M9.0's header; M9 keeps `single` and the task runtime. D3 msun rejected. D4 `actor_channel.sc` rewritten to run on `single`. D5 M1 recovers from syntax errors. D6 the Q-row tag is `// q:`.

**Review R1:** R1-D1 39 reserved words. R1-D2 prototype suite: retired forms rewritten, `unsup_*` become `ok_` tests. R1-D3 the parser accepts `test <expr> block` and local test items; M2 reports E212/E213. R1-D4 lint JSON `"code":null` + `"lint"`. R1-D5 human on stderr, NDJSON on stdout, exit 0/1/2. R1-D6 BOM skipped, stray `$` E103. R1-D7 `diverges` on `fn @` or a requirement operation E114. R1-D8 due rows in `tests/qrows.d/<milestone>.txt`.

**Review R2 (M2, M3):**
- R2-1 compile-time code sees the items declared so far; signatures and bodies see the whole unit (Q188).
- R2-2 an imported `fn @` may name private items of its unit; they are exported under hidden names (Q188).
- R2-3 only the toolchain copy of a compiler-provided unit is compiler-provided (Q189).
- R2-4 an unknown `.sci` version is stale and rebuilt (Q189).
- R2-5 uncoded compile errors use E300 with a distinct message; the `?` Option/Result mix is E300 (Q190).
- R2-6 a recursive struct by value is E300.
- R2-7 `match` on `own(T)` and closure-kind defaults as planned.
- R2-8 M2's CT interpreter owns constant folding (Q119, Q179); M3 calls it.
- R2-9 registration functions, no weak symbols; `LayoutTypeOps` owned by M3; the C compiler probe owned by M6.
- R2-10 `std/setjmp.sc` is M6's.

**Review R3 (M4, M5):**
- R3-1 `spec/examples/map.sc` fixed; tests use the real file.
- R3-2 declaration-level failures use E505/E506/E508 provisionally (Q190).
- R3-3 all prelude laws in `laws.sc`; the prelude is one unit for H.3; full prelude unit list (Q191).
- R3-4 `Index*` uniqueness by H.2, E311 at use.
- R3-5 `bool` has no ordering.
- R3-6 M4 writes `@sats` and `@inline`.
- R3-7 E017/E001 split as planned (Q192).
- R3-8 leaf borrows are not drop-live (Q192).
- R3-9 provisional codes; lint `unreachable_code`.
- R3-10 M9's forms are intrinsic calls; E304 stays in M5; M4b after M3d.

**Review R4 (M6, M8):**
- R4-1 math is CORE-MATH, binding `core-math` (Q187).
- R4-2 M6 owns every driver mechanism; M8 extends.
- R4-3 one `.sci` format (M2's).
- R4-4 link checks 3 and 5 are M7e's.
- R4-5 E214 exempts std-dir and compiler-provided units (Q189).
- R4-6 libsafec `sc_trap*` compose the trap line; the bounds message is the Q160 form (Q193).
- R4-7 INFINITY/NAN without `<math.h>`.
- R4-8 CLI spellings `--cc`, `--cc-flag`, `SAFEC_CFLAGS`, `--target`, `--out-dir`, `--keep-c`, `--emit-c`, `--no-rebuild`, `--report`, `--strict-c` (Q194).
- R4-9 layout pragmas, `asm` and `std/setjmp` lowering are M6's.
- R4-10 M6 keeps the full `posix` OS binding.
- R4-11 runtime archives `libsc_<family>_<binding>.a` in `$(B)/rt/`, tests in `tests/runtime/`.

**Review R5 (M7, M9, M10):**
- R5-1 `judge` re-checks discharge derivations; the path walk is deferred (Q198).
- R5-2 scope/task/join/sleep/checkpoint are intrinsic calls plus `bld_scope_pre_exit`.
- R5-3 parent requirement 30 split: library-dependent examples go to `tests/examples/DEFERRED`.
- R5-4 `std/atomic.sc`, `std/sync.sc` (M9) and minimal `std/dyn.sc`, `std/json.sc`, `std/test.sc` (M10) ship with the compiler; `std/assert` goes to the library plan.
- R5-5 `json.lit` is a SafeC `fn @`.
- R5-6 `spec/examples/json_rpc.sc:45` fixed (Q196).
- R5-7 `ScDyn` has a 32-bit inline length (Q196).
- R5-8 no `requires` on `Dyn.get`/`insert_at`; they trap.
- R5-9 atomic unions start with member `v` (Q197).
- R5-10 deadlines are lazy (Q197).
- R5-11 M7e fills M6's link-check slots; `laws.sc` entries via M4's generator.
- R5-12 provisional codes accepted (Q190).

**Proposals adopted (2026-12-07, user: adopt all):** Q199 `typeof(e)` in type position (M1 grammar, M2 `HT_TYPEOF` and E325, M3 resolution E323/E324, M4 generic signatures). Q200 enum `: T` and `= e` discriminants (M1, M2 `enum_discs`, M3 E326–E329, M6 typedef/switch/payload tag, M7 discriminant casts in normaliser and `judge`). Q201 `restrict` on parameters, on by default, `--restrict=off`, `pragma(no_restrict)` (M6, with/without conformance target). Q202 `vec(T, N)`/`mask(N)` with portable struct lowering and opt-in `vector_size` (target key `simd`), `pragma(target_features)` (M3 types and built-in methods, M5 unsafe rules, M6 lowering). Q203 FP reductions with fixed order (library plan) and `pragma(fp(contract|reassoc))` per unit (M6 flags, generic instances strict in `FILE.strict.c`, M7 E513). Q204 reserved names (always / pragma-only / type-position-only for `shared`, `global`, `select`), attribute pragmas, E410 (M2 reserved table, M6 lowering families). Q205 `Held(a, T)`, E332 unused lifetime parameter, const arithmetic in type arguments (M3 `cterm_arith`, M5 loans/variance, M7 agreement test, `spec/examples/tensor.sc` manifest in M10). Choices made where a proposal left a point open: `select` stays a contextual word; `restrict` on in every build mode; generic instantiations from relaxed units are strict; enum step 2 (payload tags) adopted.

**Library plan backlog** (not in M0–M10): `std/simd/x86`, `std/simd/arm` intrinsic units; `std/math` `sum`, `dot`, `norm2`, `sum_ordered` with the Q203 order; `std/slice` `chunks_mut`, `par_chunks`; `std/derive` discriminant-based `derive_eq`/`derive_hash` and `Ord` by declaration order; plus `std/assert` and the other modules of R5-4.

**Closed:** the parent plan's Testing strategy (now rule 3), requirement 30 and Non-goals updated; reviews R1–R5 applied; math source decided (CORE-MATH); M3b needs only M2d.

**Open:**
- M8 task c00 writes `runtime/math/SOURCE.md` with CORE-MATH's gap list; the orchestrator then adds one task per gap function to M8d/M8e.
- Rows Q187–Q198 default to M10 (groups G19–G21); a milestone that implements one of them may declare it `due` earlier in its `tests/qrows.d` task.
- Spec questions still listed at the end of each plan go to `compiler/docs/spec-issues.md` when the stage runs.
