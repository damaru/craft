# M6 C99 Emission, Build & Runtime — Progress Report

Tracking state: `master` after Waves 1–2 (`32fa932`, 2026-12-19). Reference plan:
`docs/plans/compiler-m6-emit-build.md`. Parallel M7/M8/M9/M10 work is
described in `compiler/docs/m7-progress.md`, `m8-progress.md`,
`m9-progress.md`, and `m10-progress.md`.

## Stage Status Overview

| Stage | Scope | Status | Verification |
|---|---|---|---|
| **M6a** | Target configuration, layout model, C compiler driver | **Complete** | `ISS-129` closed; build/hdrcheck/driver tests pass |
| **M6b** | C writer, names, mangling, checks/helpers, emitter foundations | **Complete** | `ISS-133` closed; unit/emit foundations pass |
| **M6r1** | `libcraft` core: headers, trap, platform, mem, minimal single binding, runtime docs/tests | **Complete** | `ISS-490..507` closed; `make`, `hdrcheck`, `test-rt-core` pass |
| **M6r2** | POSIX and `stdc` OS bindings, wake/signals, fs/proc/net/time, runtime tests/docs, s50 review | **Complete** | `ISS-508..539` closed; build/hdrcheck + `test-rt-os`/`test-rt` pass; s50 review merged `4c0c088` |
| **M6d1** | Driver build/link interfaces, CC invocation/diagnostics, SCI sections, build plan/run, link set/init/checks/run, report/commands/summary | **Complete** | `ISS-221..245` closed; build/hdrcheck/unit + `test-build` 17/0 pass |
| **M6c1** | Monomorphiser, dispatch, C types, names, constants, SIR emission, compile glue, emit tests/reviews | **Complete** | `ISS-541..574`, `ISS-582` (`ok_reqdispatch.craft`), `ISS-747` (`view.h` include cleanup) closed; `emit` **33/0/0 xfail** |
| **M6c2** | Intrinsics, drop glue, closures, trait objects, requires, foreign, main, setjmp, vec methods | **Complete** | `glue.c`, `closure_emit.c`, `vtable.c`, `requires.c`, `intrin_{asm,setjmp,vec,tab}.c`, `emit_fn.c` `argc`/`argv` main, `emit_call.c` wiring, `ISS-748`, `ISS-653` (plain/stack closures), `ISS-712` (`raw_ptr`), `ISS-713` (`goto`), `ISS-177`/`ISS-128` (layout) fixed; `test-intrin` `276 intrinsics, 0 missing` |
| **M6d2** | Unit pipeline, FILE.crafti staleness/`--force`, `@fnsum` summaries | **Complete** | `--force` flag in `options.{h,c}`/`build_plan.c`; `@fnsum` populated from `Summary` in `unit_pipe.c`; `tests/build/m6d2_two_unit/run.sh` PASS (`build`: 23/0) |
| **M6e** | Conformance matrix, `--restrict=off`, Q rows, docs | **Complete** | Full matrix PASS (`test-unit`, `test-rt`, `test-cli`, `test-intrin`, `hdrcheck`, `qcheck` 166/205, `tests/build/run.sh` 23/0, `tests/run.sh emit` 33/0/0, full conformance 1509/0/0) |
| **Tier-3 M6** | restrict aliasing contract (708), setjmp auto-volatile/E407 (709), shared goto cleanup ladders (710) | **Complete (`923b0aa`)** | `test_lw_restrict`, `test_lw_defer_ladder`, `unsafe/` 63/0, `spec/memory.md` §3 & `spec/errors.md` §5 updated |
| **ISS-749** | Wire `craft build` through SIR lowering + M6r1 runtime instead of legacy `emit_unit`/`libcraft.a` | **Complete, merged `c44ad62`** | Rebased onto master `87d7743`, build/hdrcheck/unit/qcheck/CLI/build pass; c50-c54 + `ok_held` pass; `ISS-749`, `ISS-575..579`, `ISS-588` closed |

Latest verified master state (2026-12-20): `check_prelude.sh`,
`book/verify.sh` (41/41), `make -C compiler -j8 build rt-archives judge
hdrcheck test-unit test-rt test-cli test-intrin qcheck` (**1,236 intrinsics,
0 missing** with Q179 `TABLE=live`; **205/205** Q-rows, 0 untested),
`tests/scripts/test_codes_covered.sh` (35/35, 0 waived),
`tests/build/run.sh` (23/0), `tests/run.sh emit` (39/0, 0 xfail — incl.
`ok_const_fn_table`, `ok_closures_heap`, `ok_int_methods_q179`), and full
conformance (**1,527/0/0**). Method mangling (`names.c` `self_ty` fallback)
and `consts.c` non-scalar `hir_static_init` fallback are also complete.

## Completed Work

### M6a / M6b — target, layout, C compiler driver, emission foundations

- Target configuration, layout model and C-compiler driver (`src/sema/tcfg.*`,
  `src/lower/layout.*`, `src/lower/cint.*`, `src/driver/target.*` /
  `ccflags`, `ccprobe`, `ccrun`, driver options, `docs/target-format.md`).
- C writer, mangling, reserved names, layout checks and helper emission
  (`cwriter.*`, `mangle.*`, `cnames.*`, `cconst.*`, `chelp*.*`).
- The native slice foundations remain in `emit_expr.c`, `emit_type.c`,
  `emit_item.c` etc.; `craft build` now routes through the M6c1 SIR lowering
  (`ISS-749`), with the legacy path retained only in `cmd_build_legacy.c`.

### M6r1 — libcraft core (`ISS-490..507` closed)

- Public/internal runtime headers: `runtime/include/craft_os.h`,
  `craft_thread.h`, `craft_base.h`, `craft_trap.h`, config headers
  `runtime/os/{posix,stdc}/craft_os_conf.h`.
- Trap/abort/platform/mem/single sources under `runtime/trap/`,
  `runtime/platform/`, `runtime/mem/`, `runtime/thread/single/`, plus
  `runtime/rtt*.c`/`runtime/trap/trapfmt.c`; `docs/runtime.md`; r40 review
  fixes.
- Build archives: `compiler/mk/runtime.mk` (`libsc_trap.a`,
  `libsc_platform.a`, `libsc_mem.a`, `libsc_thread_single.a`, OS archives);
  runtime tests `test-rt-core`.

### M6r2 — OS bindings (`ISS-508..539` closed)

- `posix` profile internal header + 89 source objects: `sc_errmap.c`,
  `sc_os_*`, `envsnap.c`, `wake.c`/`wake_wait.c`, signal `sigtab`/`sc_sig_*`,
  fs/process/net/time sources, `net_internal.h`.
- `stdc` profile: 17 `runtime/os/stdc/` sources (args/env/stdin lock/signals/
  time/system/entropy forwarding).
- Counted implementation tasks: `s01` headers, `s10..s30` POSIX/stdc sources,
  `s40..s47` runtime tests, docs `docs/runtime-os.md`, `test_posix_link.sh`;
  `s50` review merge to `4c0c088`.
- Runtime test suite: `test_posix_os`, `test_stdc_os`, `test_posix_fs`,
  `test_posix_proc`, `test_posix_net`, `test_posix_sig_time`, plus core tests.

### M6d1 — driver/build/link (`ISS-221..245` closed)

- Driver headers and stubs: `src/driver/{build,link,sumry,report}.h`,
  `lchk_coh.c`, `lchk_proofdeps.c`, `lchk_gate.c`.
- Code: `ccinv.c`, `ccerr.c`, `ldmsg.c`, `sci_m6.c`, `sci_fnsum.c`,
  `report.c`, `cmd_build.c`, `cmd_link.c`, `cmd_demangle.c`, `sumry.c`,
  `build_plan.c`, `build_run.c`, `link_set.c`, `link_init.c`,
  `link_checks.c`, `lchk_cnames.c`, `lchk_prelude.c`, `link_run.c`.
- Tests/docs: `tests/build/run.sh` / `link_e2e`, `mk/build.mk`,
  `docs/build.md`, driver unit tests (`test_drv_opts`, `ccinv`, `ccerr`,
  `sci`, `plan`, `linkset`, `init`).
- `ISS-749` replaced the legacy `emit_unit`/`emit_unit_c` + monolithic
  `libcraft.a` path in `cmd_build.c` with `build_plan` / `build_run_plan` /
  `unit_compile` + M6r1 `libsc_*` archives; legacy code is now in
  `cmd_build_legacy.c`.

### M6c1 — SIR lowering and C emission (code + fixtures merged; reviews/3 xfails pending)

Code tasks (`ISS-541..574` closed; merged `74f7753`, `618ad5a`, `953be12`,
`372b092`, `cdd707e`, `2eb0408`, integration `7c857e2`):

- **Scaffold c01–c04**: `src/lower/view.h` (566 lines, 243 `lv_*` inline
  accessors), `mono.h`, `ctype.h`, `names.h`, `emit.h` (EmitCx native slice
  + opaque `Emit` SIR interface), `intrin.h`, `lower.h`, `restrict.h`;
  `tests/emit/mode`, `tests/emit/lib/out.craft`, `tests/build/mode`.
- **c10–c16**: `mono.c`, `mono_subst.c`, `mono_int.h`,
  `ctype.c`/`ctype_agg.c`/`ctype_order.c`/`ctype_int.h`, `names.c`/
  `names_int.h`, `consts.c`/`consts.h`; `test_lw_sir_c10`, `test_lw_sir_c15`.
- **c17–c25**: `emit_fn.c`, `emit_operand.c`, `emit_place.c`,
  `emit_rv_arith.c`, `emit_rv_unop.c`, `emit_rv_cast.c`, `emit_rv_ref.c`,
  `emit_rv_aggr.c`, `emit_rv_slice.c`, private `emit_int.h`;
  `test_lw_emit_fn`, `test_lw_emit_rv`.
- **c26–c35**: `emit_term.c`, `emit_call.c`, `emit_stmt.c`,
  `sumry_note.c`, `emit_hdrs.c`, `reqcall.c`, `ctype_vec.c`, `emit_vec.c`,
  `restrict.c`, `emit_attrs.c`.
- **c40–c43**: `emit_c.c`, `lower_api.c`, `emit_unit.c`, `unit_pipe.c/.h`,
  `test_lw_emit_c`, `test_lw_emit_unit`, `cmd_compile.c` wiring.
- Integration fixes `7c857e2`: `lower_unit` delegates to `emit_unit_lower`,
  hook/discharge defaults, duplicate unit-test stubs removed, null
  `CV_BYTES`/`CV_STR` aggregate `.len` guard.
- Post-merge fixes from t60 and ISS-749: per-body local C-name cache in
  `emit_int.h`/`emit_fn.c`; `em_type_name`/`em_type_decl` in
  `emit_operand.c` used across SIR emitters (ADT/wrapper/vec type spelling);
  Held temp `(void)` cast; `test_lw_emit_rv` const-ref cast expectation
  corrected to `const int32_t *`; obsolete c17
  `restrict_param`/`emit_fn_attrs` stubs removed from
  `test_lw_emit_fn`/`test_lw_emit_rv`; c50-c54 SIR/zero-length/checker fixes
  and M6r1 archive linking from ISS-749.

Tests/reviews merged:

- **t60 — c60–c64** (`ad29399` → rebased `897f261`; final `f5c0c7c`; merged
  `17eaab3`):
  - c60 `ok_restrict.craft` PASS (`// q: Q201`)
  - c61 `ok_vec_ops.craft` XFAIL (`q: Q202`; vec methods/`i31` pending; pure
    lane-wise operators lower/compile in SIR in both `portable` and
    `simd=vector_size`)
  - c62 `ok_attrs.craft` PASS (`q: Q204`; `test_lw_attrs.c` extended with
    GNU/MSVC/clang family table)
  - c63 `ok_held.craft` PASS after ISS-749 (`q: Q205`; was xfail under native
    emitter, now SIR build omits Held correctly; `ISS-588` closed)
  - c64 `tests/build/fp_relax/*` PASS 9/9; wired into `tests/build/run.sh`
    (`q: Q203`; contract/reassoc/strict flags, report, strict C file, SCI
    hash)
  - Closed `ISS-585/587/589`; `ISS-588` closed after ISS-749; only
    `ISS-586` (ok_vec_ops) remains xfail from t60.
- **t55 — c55–c59** (`deba281` → rebased `a1f4fe1`; merged `ed64b0b`):
  - c55 `ok_enum_match.craft`, `ok_tuple.craft` PASS (`q: Q50`)
  - c56 `ok_const_static.craft`, `ok_float_const.craft` PASS (`q: Q155 Q161`)
  - c57 `ok_names.craft`, `ok_foreign.craft` PASS; `ok_main_forms.craft` XFAIL
    (`q: Q70 Q148`; SIR emit_main pending in M6c2)
  - c58 `ok_reqdispatch.craft` XFAIL (check passes; SIR generic/where/Iterator
    lowering pending) (`q: Q71`)
  - c59 `ok_enum_repr.craft` + `tests/build/enum_cabi` PASS (`q: Q200`; C ABI
    cross-check); also fixed `NF_EXPORT` → `DF_EXPORT_C` exact C names in
    `sema/hir_build_fn.c` and `lower/emit_expr.c`
  - Closed `ISS-580/581/584`; `ISS-582/583` remain open xfail carries.
- **c71 review** (`108e530` → merged `fd344a8`, `ISS-591` closed):
  - Report `docs/reviews/m6c1-view.md`; 243 `lv_*` accessors; found 13
    `src/lower/*.c` direct `sema/hir.h` includes, 2 non-view headers, and
    accessor gaps. Follow-up filed as **ISS-747**.
- **t50 — c50–c54** (`8ccb457`, rebased `26914d6`; merged via ISS-749
  `c44ad62`):
  - Fixtures `ok_int_wrap.craft/.out`, `ok_div_shift_cast.craft`, `trap_div0.craft`,
    `trap_div_min.craft`, `trap_shift.craft`, `trap_f2i.craft`, `trap_char_cast.craft`,
    `ok_struct_array.craft`, `ok_zero_len.craft`, `ok_slice_str.craft`,
    `trap_bounds.craft`, `trap_bounds_neg.craft`, plus `tests/lib/mode.sh` real
    compile/run modes (`craft compile --out-dir --strict-c`; `craft build
    --out-dir -o --strict-c`).
  - With ISS-749, all 12 fixtures pass: strict-C compile, `.out` output,
    and exact Q160 trap messages via the M6r1 runtime; `ISS-575..579`
    closed.
- **ISS-749** (`fbda4bb` → rebased `34b619a`; merged `c44ad62`): `craft
  build` now routes through `build_plan`/`build_run_plan`/`unit_compile` and
  links M6r1 `libsc_*` archives in the required order, selecting posix/stdc
  bindings; legacy build retained in `cmd_build_legacy.c`. Supporting fixes
  in `build_plan.c`, `build_run.c`, `unit_pipe.c`, `link_run.c`, SIR
  lowering (`consts.c`, `ctype.c`, `ctype_agg.c`, `emit_*`), `sir/build_operand.c`,
  checker/sema modules, and runtime `craft_base.h`. `ISS-749` closed.

Pending M6c1 follow-ups:

- **c70** emitted-C review under GCC and Clang `-Wall -Wextra -pedantic
  -Werror -O2` and lowering-rule comparison (`ISS-590`).
- **ISS-747** view.h include/accessor cleanup (`lv_def_variants` added in
  `fe57167`).
- Remaining xfail: `ok_reqdispatch` (`ISS-582`, blocked on M5 SIR
  `for`-in-Iterator lowering in `sir/build_for.c`, generic implementation
  type-argument propagation in `sir/build_call.c`, and `Drop(Guard)`
  elaboration). `ok_main_forms` (`ISS-583`) and `ok_vec_ops` (`ISS-586`)
  are now **PASS**.

### M6c2 — intrinsics, glue, closures, trait objects (Complete — `fe57167`)

Merged (`ISS-592` umbrella):

- **Scaffold**:
  - i01/i03 headers `glue.h`, `closure.h`, `vtable.h`, `requires.h` —
    `0501b8e` merged `7012bf5`; `ISS-593/595` closed.
  - i02 `tests/emit/intrin_cov.sh` + `mk/emit.mk` (`TEST_TARGETS +=
    test-intrin`) — `93cecc7`/`8a8dd88`, merged `dbccb9e`; `ISS-594` closed.
- **Core emitters (`i10–i19`)**:
  - `intrin.c`, `intrin_alloc.c`, `intrin_mem.c`, `intrin_trap.c`,
    `intrin_int_checked.c`, `_sat.c`, `_wrap.c`, `_bits.c`, `_misc.c`,
    `intrin_conv.c` (`ISS-596..605` closed).
  - **`ISS-748` fixed (`fe57167`)**: plain-enum `from_int` discriminant
    `switch` in `intrin_conv.c` (via `lv_def_variants` in `view.h`) and
    well-defined two's-complement signed shifts in `intrin_int_wrap.c`,
    `intrin_int_sat.c`, and `intrin_int_checked.c`.
- **Remaining emitters & wiring (`i20–i41`, `fe57167`)**:
  - `src/lower/glue.c` (`glue_needs_drop`), `closure_emit.c`, `vtable.c`,
    `requires.c` (respects `e->discharged` for M7 C.3a), `intrin_asm.c`,
    `intrin_setjmp.c` (sets `e->fn_volatile`), `intrin_vec.c` (all 16
    `vec`/`mask` methods in portable and `simd=vector_size` modes), and
    `intrin_tab.c` (276-entry `intrin_groups[]` master table).
  - `emit_fn.c`: `fn main(argc: i32, argv: slice(_, ptr u8))` entry
    lowering with `sc_program_init(sc_argc, sc_argv)`.
  - `emit_call.c`: wired all `IN_BOX*`/`IN_UNBOX`/`IN_FREE`,
    `IN_SWAP`/`REPLACE`/`TAKE`, `IN_VOLATILE_*`, `IN_GET_UNCHECKED*`,
    `IN_SETJMP`/`LONGJMP`, `IN_ASM`, and `IN_VEC_*` intrinsics.
- **Tests (`fe57167`)**:
  - Un-xfailed `tests/emit/ok_main_forms.craft` and `tests/emit/ok_vec_ops.craft`
    (verified in both portable and `simd=vector_size` modes).
  - Added `tests/emit/ok_vec_methods.craft`, `tests/emit/ok_mem_ops.craft`, and
    `tests/emit/ok_box_free.craft`.
  - Verification: `test-intrin` (`276 intrinsics, 0 missing`), `hdrcheck`,
    `qcheck`, and `tests/run.sh emit` (27 pass, 0 fail, 1 xfail).

### M6d2 — unit pipeline, `--force`, `@fnsum` in `.crafti` (Complete — `5e32f28`)

- Added `--force` CLI flag (`src/driver/options.{h,c}`, `src/sema/sema.h`,
  `src/driver/cmd_build.c`, `src/driver/build_plan.c`) to force rebuild of
  all source units regardless of `.crafti` freshness.
- Wired lowered `Summary` records into `sci_fnsum_add` before
  `iface_write_atomic` in `src/driver/unit_pipe.c` so emitted `.crafti`
  interfaces carry `@fnsum` sections.
- Added `tests/build/m6d2_two_unit/run.sh` covering two-unit `--strict-c`
  builds, `@fnsum` presence in `util.crafti`, `--force` rebuilds, and
  `--restrict=off` builds (`tests/build/run.sh`: 18 passed, 0 failed).

### M6e & Tier-3

- **M6e (`5e32f28`)**: full verification matrix passes (`test-unit`,
  `test-rt`, `test-cli`, `test-intrin`, `hdrcheck`, `qcheck`,
  `tests/build/run.sh` 18/0, `tests/run.sh emit` 27/0/1 xfail);
  `--restrict=off` and `--target-key=simd=vector_size` verified end-to-end;
  lowering/build/runtime/target docs present under `compiler/docs/`.
- **Tier-3 (optional follow-ups)**: `ISS-708` restrict aliasing contract,
  `ISS-709` setjmp auto-volatile/E407, `ISS-710` shared goto cleanup
  ladders for defer.
- **ext-tests / stdlib-v2 carries**: `ISS-711..746`.

## Completed branch: ISS-749 (`craft build` runtime/SIR path)

Merged as master `c44ad62` (branch commit `34b619a`, rebased onto master
`87d7743`; includes t50 commit `26914d6`). Worktree
`craft-wt-m6-749` and the rewritten `craft-m6-t50` branch were removed.

Key changes:

- `compiler/src/driver/cmd_build.c` rewritten to use
  `build_plan`/`build_run_plan`/`unit_compile` SIR pipeline; legacy build
  implementation moved to `cmd_build_legacy.c`.
- `build.h`, `build_plan.c`, `build_run.c`, `unit_pipe.c/.h`, `link_run.c`
  updated for archive planning/linking of M6r1 `libsc_*` archives in required
  order and target-selected posix/stdc bindings.
- SIR/lowerer/checker/sema fixes required by c50-c54: `chelp_shift.c`,
  `consts.c`, `ctype.c`, `ctype_agg.c`, `emit_call.c`, `emit_fn.c`,
  `emit_int.h`, `emit_operand.c`, `emit_place.c`, `emit_sir_stmt.c`,
  `emit_term.c`, `emit_type.c`, `emit_unit.c`, `sir/build_operand.c`,
  `check/check.h`, `check/check_fn.c`, `sema/modules.c/.h`, `sema/sema.c`,
  runtime `craft_base.h` additions.
- Validation: build, hdrcheck, full unit (198), `qcheck`, CLI (93 + 18 build),
  `tests/build/run.sh` 17/0, emit 22 pass / 3 known xfail; c50-c54 + `ok_held`
  pass with exact Q160 trap messages and strict-C compile.

## Test/verification commands

Run from the repository root (or `compiler/` with `make ...`):

```sh
make -C compiler -j8
make -C compiler hdrcheck
make -C compiler test-unit -j8
make -C compiler qcheck
make -C compiler test-cli
sh compiler/tests/build/run.sh
sh compiler/tests/run.sh emit
sh compiler/tests/run.sh -j 8
sh compiler/tests/run.sh conc
make -C compiler test-rt
make -C compiler test-intrin
```

Known current expected emit results on `master` (post-Wave 3): all M6c1/M6c2
fixtures plus Wave 1–3 regression fixtures **PASS** (`tests/emit`: **36/36,
0 xfail**; `tests/stdlib`: **9/9** incl. `ok_std_user_error_where` generic
`where Error(T)` build & run; `tests/build/run.sh`: **23/23**; GCC & Clang
`-std=c99 -Wall -Wextra -pedantic -Werror -O2` audit: **18/18**). Parallel
M7/M8/M9/M10 have their own status in `compiler/docs/m{7,8,9,10}-progress.md`.

## Open issue map

- **M6c1**: **Complete** (`ISS-582` `ok_reqdispatch` fixed; `ISS-590` c70
  GCC/Clang `-O2 -Werror` audit fixed & verified; `ISS-747` `view.h` include
  cleanup done; `ISS-575..589` closed).
- **M6c2**: **Complete** (`fe57167`; `ISS-592..619`, `ISS-748` resolved).
- **M6d2**: **Complete** (`5e32f28`; `--force`, `@fnsum` in `.crafti`,
  two-unit/restrict build test).
- **M6e**: **Complete** (`5e32f28`; full matrix verified).
- **Tier-3 & Wave 1–3 fixes**: `ISS-708..710` (restrict, setjmp auto-volatile,
  defer cleanup ladders) **closed**; `ISS-128`, `ISS-177`, `ISS-653` (stack
  closures), `ISS-655`, `ISS-665`, `ISS-666`, `ISS-668`, `ISS-670`, `ISS-703`,
  `ISS-711..746` (incl. `ISS-715` `ext-tests` `c-tests`+`clang-c` unsafe
  migration) **closed**.
- **Remaining M6 follow-ups**: SIR `consts.c:const_static_decl` for
  non-scalar-`CtVal` consts; `own`/`gc` heap closure lowering; Q179 integer
  method table (`TABLE=live` in `gen_ints.sh` + `intrin_tab.c`).
- **Parallel milestones**: see `compiler/docs/m{7,8,9,10}-progress.md` and
  `compiler/docs/pending-items.md`.
