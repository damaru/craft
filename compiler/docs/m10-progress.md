# M10 Dynamic Files, `safec test`, & Conformance — Progress Report

Branch: `master` (completed after M6–M9)
Reference: `spec/dyn.md`, `spec/lib/dyn.md`, `spec/lib/json.md`, `spec/lib/test.md`

## Completed

| Stage | Scope | Files | Verification |
|---|---|---|---|
| **M10a (Dyn)** | 16-byte `sc_dyn` tagged union, constructors/extractors, shared `sc_dyn_list_t`, insertion-ordered O(1) `sc_dyn_map_t`, exact `Int`/`Float` `deep_eq`, ordering, wrapping `i64` arithmetic, `sc_vm_*` host API | `runtime/include/safec_dyn.h`, `runtime/dyn/{dyn_priv.h,scd_core.c,scd_list.c,scd_map.c,scd_ops.c,scd_vm.c}`, `mk/z_rt_dyn.mk` | `make test-rt-dyn` PASS (ASan+UBSan, incl. 10k-key map & exact Int/Float), `tests/runtime/hdrcheck.sh` PASS |
| **M10a (JSON)** | RFC 8259 `sc_json_parse` (UTF-8, surrogate pairs, no BOM skip, depth limit, `INT64_MIN`/overflow, duplicate keys) & `sc_json_write` (compact/pretty, shortest round-trip `f64`, `-0.0`, escapes, cycle & non-serializable checks) | `runtime/include/safec_json.h`, `runtime/json/{sc_json_parse.c,sc_json_write.c}` | `make test-rt-json` PASS (ASan+UBSan), `tests/runtime/hdrcheck.sh` PASS |
| **M10b (Stdlib)** | `compiler/std/dyn.sc`, `compiler/std/json.sc`, `compiler/std/test.sc` | `compiler/std/{dyn,json,test}.sc` | `safec check` PASS on all 3 stdlib modules |
| **M10c (Dyn frontend & lowering)** | `pragma(dynamic)` `DynHooks` (`tc_set_dyn_hooks`), `list[...]` / `map{...}` (`HK_DYN_LIST`/`HK_DYN_MAP`) typing, SIR lowering (`IN_DYN_LIST`/`IN_DYN_MAP`), and C99 lowering to `libsc_dyn.a` (`sc_dyn_list_new`/`push`, `sc_dyn_map_new`/`set_str`) linked with `libsc_gc_boehm.a -lgc` | `src/dyn/{dyn.h,dyn_hooks.c,dyn_emit.c}`, `src/sema/hir_build_expr.c`, `src/sir/intrin.def`, `src/lower/emit_hdrs.c`, `src/driver/{cmd_check,cmd_build,unit_pipe,link_run,sumry}.c`, `tests/dyn/ok_dyn_list_map.sc`, `tests/build/m10_dyn_e2e/run.sh` | `sh tests/run.sh dyn` PASS, `tests/build/m10_dyn_e2e/run.sh` PASS (`build`: 23/0), `hdrcheck` PASS |
| **M10d (`safec test` runtime & CLI)** | Isolated child-process runner (`fork` + record pipe + timeout + TAP 13 + `--filter` + `--list` + `--no-isolate`), `DK_TEST` HIR/typeck/SIR/C99 lowering, and `safec test` CLI driver | `runtime/include/safec_testrun.h`, `runtime/testrun/sc_testrun.c`, `mk/z_rt_testrun.mk`, `src/driver/{cmd_test.c,cmds.c,cmd_sema.h,options.{h,c}}`, `src/sema/{sema.c,hir_build_item.c,item_ty.c,unit.c,body.c}`, `src/sir/build_fn.c`, `src/lower/emit_unit.c` | `make test-rt-testrun` PASS, `tests/build/m10_test_cmd/run.sh` PASS (TAP 13, `--filter`, isolated trap/crash exit 1), `build`: 22/0 |
| **M10e (Verification)** | Full compiler, runtime, CLI, build, emit, proof, conc, dyn, and Q-row verification (`test_codes_covered.sh` 0 waivers) | `tests/build/run.sh`, `tests/run.sh`, `make test-unit test-rt test-cli hdrcheck qcheck` | All suites PASS (`1509/0/0` conformance, `166/205` Q-rows, `16/123` §15.2 codes lack `err_`) |
