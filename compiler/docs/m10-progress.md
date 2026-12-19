# M10 Dynamic Files, `safec test`, & Conformance — Progress Report

Branch: `m8-caps-math` (merged to `master` at `b72b5b6`)
Reference: `spec/dyn.md`, `spec/lib/dyn.md`, `spec/lib/json.md`

## Completed

| Stage | Scope | Files | Verification |
|---|---|---|---|
| **M10a (Dyn)** | 16-byte `sc_dyn` tagged union, constructors/extractors, shared `sc_dyn_list_t`, insertion-ordered O(1) `sc_dyn_map_t`, exact `Int`/`Float` `deep_eq`, ordering, wrapping `i64` arithmetic, `sc_vm_*` host API | `runtime/include/safec_dyn.h`, `runtime/dyn/{dyn_priv.h,scd_core.c,scd_list.c,scd_map.c,scd_ops.c,scd_vm.c}`, `mk/z_rt_dyn.mk` | `make test-rt-dyn` PASS (ASan+UBSan, incl. 10k-key map & exact Int/Float), `tests/runtime/hdrcheck.sh` PASS |
| **M10a (JSON)** | RFC 8259 `sc_json_parse` (UTF-8, surrogate pairs, no BOM skip, depth limit, `INT64_MIN`/overflow, duplicate keys) & `sc_json_write` (compact/pretty, shortest round-trip `f64`, `-0.0`, escapes, cycle & non-serializable checks) | `runtime/include/safec_json.h`, `runtime/json/{sc_json_parse.c,sc_json_write.c}` | `make test-rt-json` PASS (ASan+UBSan), `tests/runtime/hdrcheck.sh` PASS |

## Remaining
- M10b: `compiler/std/dyn.sc`, `compiler/std/json.sc` (`json.lit` comptime parser), `compiler/std/test.sc`.
- M10c: `pragma(dynamic)` desugaring via M3 `DynHooks` (`tc_set_dyn_hooks`).
- M10d: `safec test` runner (`libsc_testrun.a`, isolated child processes, TAP output).
- M10e: Annex A Q-row audit (`make qcheck STRICT=1 DUE=M10`) & `spec/examples` / `book/examples` gate.
