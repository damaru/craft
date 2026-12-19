# M6 C99 Emission, Build & Runtime — Progress Report

Tracking state: `master` after M6c2 (`fe57167`) + M6d2/M6e completion (2026-12-19). Reference plan:
`docs/plans/compiler-m6-emit-build.md`. Parallel M7/M8/M9/M10 work is
described in `compiler/docs/m7-progress.md`, `m8-progress.md`,
`m9-progress.md`, and `m10-progress.md`.

## Stage Status Overview

| Stage | Scope | Status | Verification |
|---|---|---|---|
| **M6a** | Target configuration, layout model, C compiler driver | **Complete** | `ISS-129` closed; build/hdrcheck/driver tests pass |
| **M6b** | C writer, names, mangling, checks/helpers, emitter foundations | **Complete** | `ISS-133` closed; unit/emit foundations pass |
| **M6r1** | `libsafec` core: headers, trap, platform, mem, minimal single binding, runtime docs/tests | **Complete** | `ISS-490..507` closed; `make`, `hdrcheck`, `test-rt-core` pass |
| **M6r2** | POSIX and `stdc` OS bindings, wake/signals, fs/proc/net/time, runtime tests/docs, s50 review | **Complete** | `ISS-508..539` closed; build/hdrcheck + `test-rt-os`/`test-rt` pass; s50 review merged `4c0c088` |
| **M6d1** | Driver build/link interfaces, CC invocation/diagnostics, SCI sections, build plan/run, link set/init/checks/run, report/commands/summary | **Complete** | `ISS-221..245` closed; build/hdrcheck/unit + `test-build` 17/0 pass |
| **M6c1** | Monomorphiser, dispatch, C types, names, constants, SIR emission, compile glue, emit tests/reviews | **Complete (1 xfail carry)** | `ISS-541..574` closed; `ok_main_forms` and `ok_vec_ops` now PASS; only `ok_reqdispatch` (`ISS-582`, SIR protocol-for + generic sat targs) remains xfail |
| **M6c2** | Intrinsics, drop glue, closures, trait objects, requires, foreign, main, setjmp, vec methods | **Complete** | `glue.c`, `closure_emit.c`, `vtable.c`, `requires.c`, `intrin_{asm,setjmp,vec,tab}.c`, `emit_fn.c` `argc`/`argv` main, `emit_call.c` wiring, `ISS-748` fixed; `test-intrin` `276 intrinsics, 0 missing`; `emit` 27/0/1 xfail |
| **M6d2** | Unit pipeline, FILE.sci staleness/`--force`, `@fnsum` summaries | **Complete** | `--force` flag in `options.{h,c}`/`build_plan.c`; `@fnsum` populated from `Summary` in `unit_pipe.c`; `tests/build/m6d2_two_unit/run.sh` PASS (`build`: 18/0) |
| **M6e** | Conformance matrix, `--restrict=off`, Q rows, docs | **Complete** | Full matrix PASS (`test-unit`, `test-rt`, `test-cli`, `test-intrin`, `hdrcheck`, `qcheck`, `tests/build/run.sh` 18/0, `tests/run.sh emit` 27/0/1 xfail); `--restrict=off` and `simd=vector_size` verified |
| **Tier-3 M6** | restrict aliasing contract (708), setjmp auto-volatile/E407 (709), shared goto cleanup ladders (710) | **Pending** | `ISS-708..710` open |
| **ISS-749** | Wire `safec build` through SIR lowering + M6r1 runtime instead of legacy `emit_unit`/`libsafec.a` | **Complete, merged `c44ad62`** | Rebased onto master `87d7743`, build/hdrcheck/unit/qcheck/CLI/build pass; c50-c54 + `ok_held` pass; `ISS-749`, `ISS-575..579`, `ISS-588` closed |

Latest verified master state at `c44ad62`: `make -C compiler -j8`,
`hdrcheck`, full `test-unit` (198 pass), `qcheck`, `test-cli` (93 CLI + 18
build), `tests/build/run.sh` (17/0), and `tests/run.sh emit` (22 pass, 0
failed, 3 known xfail: `ok_main_forms`, `ok_reqdispatch`, `ok_vec_ops`).
`ISS-749` also reports the remaining full-conformance failures are
pre-existing on its parent `e816b7d` and outside this change.

## Completed Work

### M6a / M6b — target, layout, C compiler driver, emission foundations

- Target configuration, layout model and C-compiler driver (`src/sema/tcfg.*`,
  `src/lower/layout.*`, `src/lower/cint.*`, `src/driver/target.*` /
  `ccflags`, `ccprobe`, `ccrun`, driver options, `docs/target-format.md`).
- C writer, mangling, reserved names, layout checks and helper emission
  (`cwriter.*`, `mangle.*`, `cnames.*`, `cconst.*`, `chelp*.*`).
- The native slice foundations remain in `emit_expr.c`, `emit_type.c`,
  `emit_item.c` etc.; `safec build` now routes through the M6c1 SIR lowering
  (`ISS-749`), with the legacy path retained only in `cmd_build_legacy.c`.

### M6r1 — libsafec core (`ISS-490..507` closed)

- Public/internal runtime headers: `runtime/include/safec_os.h`,
  `safec_thread.h`, `safec_base.h`, `safec_trap.h`, config headers
  `runtime/os/{posix,stdc}/safec_os_conf.h`.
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
  `libsafec.a` path in `cmd_build.c` with `build_plan` / `build_run_plan` /
  `unit_compile` + M6r1 `libsc_*` archives; legacy code is now in
  `cmd_build_legacy.c`.

### M6c1 — SIR lowering and C emission (code + fixtures merged; reviews/3 xfails pending)

Code tasks (`ISS-541..574` closed; merged `74f7753`, `618ad5a`, `953be12`,
`372b092`, `cdd707e`, `2eb0408`, integration `7c857e2`):

- **Scaffold c01–c04**: `src/lower/view.h` (566 lines, 243 `lv_*` inline
  accessors), `mono.h`, `ctype.h`, `names.h`, `emit.h` (EmitCx native slice
  + opaque `Emit` SIR interface), `intrin.h`, `lower.h`, `restrict.h`;
  `tests/emit/mode`, `tests/emit/lib/out.sc`, `tests/build/mode`.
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
  - c60 `ok_restrict.sc` PASS (`// q: Q201`)
  - c61 `ok_vec_ops.sc` XFAIL (`q: Q202`; vec methods/`i31` pending; pure
    lane-wise operators lower/compile in SIR in both `portable` and
    `simd=vector_size`)
  - c62 `ok_attrs.sc` PASS (`q: Q204`; `test_lw_attrs.c` extended with
    GNU/MSVC/clang family table)
  - c63 `ok_held.sc` PASS after ISS-749 (`q: Q205`; was xfail under native
    emitter, now SIR build omits Held correctly; `ISS-588` closed)
  - c64 `tests/build/fp_relax/*` PASS 9/9; wired into `tests/build/run.sh`
    (`q: Q203`; contract/reassoc/strict flags, report, strict C file, SCI
    hash)
  - Closed `ISS-585/587/589`; `ISS-588` closed after ISS-749; only
    `ISS-586` (ok_vec_ops) remains xfail from t60.
- **t55 — c55–c59** (`deba281` → rebased `a1f4fe1`; merged `ed64b0b`):
  - c55 `ok_enum_match.sc`, `ok_tuple.sc` PASS (`q: Q50`)
  - c56 `ok_const_static.sc`, `ok_float_const.sc` PASS (`q: Q155 Q161`)
  - c57 `ok_names.sc`, `ok_foreign.sc` PASS; `ok_main_forms.sc` XFAIL
    (`q: Q70 Q148`; SIR emit_main pending in M6c2)
  - c58 `ok_reqdispatch.sc` XFAIL (check passes; SIR generic/where/Iterator
    lowering pending) (`q: Q71`)
  - c59 `ok_enum_repr.sc` + `tests/build/enum_cabi` PASS (`q: Q200`; C ABI
    cross-check); also fixed `NF_EXPORT` → `DF_EXPORT_C` exact C names in
    `sema/hir_build_fn.c` and `lower/emit_expr.c`
  - Closed `ISS-580/581/584`; `ISS-582/583` remain open xfail carries.
- **c71 review** (`108e530` → merged `fd344a8`, `ISS-591` closed):
  - Report `docs/reviews/m6c1-view.md`; 243 `lv_*` accessors; found 13
    `src/lower/*.c` direct `sema/hir.h` includes, 2 non-view headers, and
    accessor gaps. Follow-up filed as **ISS-747**.
- **t50 — c50–c54** (`8ccb457`, rebased `26914d6`; merged via ISS-749
  `c44ad62`):
  - Fixtures `ok_int_wrap.sc/.out`, `ok_div_shift_cast.sc`, `trap_div0.sc`,
    `trap_div_min.sc`, `trap_shift.sc`, `trap_f2i.sc`, `trap_char_cast.sc`,
    `ok_struct_array.sc`, `ok_zero_len.sc`, `ok_slice_str.sc`,
    `trap_bounds.sc`, `trap_bounds_neg.sc`, plus `tests/lib/mode.sh` real
    compile/run modes (`safec compile --out-dir --strict-c`; `safec build
    --out-dir -o --strict-c`).
  - With ISS-749, all 12 fixtures pass: strict-C compile, `.out` output,
    and exact Q160 trap messages via the M6r1 runtime; `ISS-575..579`
    closed.
- **ISS-749** (`fbda4bb` → rebased `34b619a`; merged `c44ad62`): `safec
  build` now routes through `build_plan`/`build_run_plan`/`unit_compile` and
  links M6r1 `libsc_*` archives in the required order, selecting posix/stdc
  bindings; legacy build retained in `cmd_build_legacy.c`. Supporting fixes
  in `build_plan.c`, `build_run.c`, `unit_pipe.c`, `link_run.c`, SIR
  lowering (`consts.c`, `ctype.c`, `ctype_agg.c`, `emit_*`), `sir/build_operand.c`,
  checker/sema modules, and runtime `safec_base.h`. `ISS-749` closed.

Pending M6c1 items:

- **c70** emitted-C review under GCC and Clang `-Wall -Wextra -pedantic
  -Werror -O2` and lowering-rule comparison (`ISS-590`).
- **ISS-747** view.h include/accessor cleanup.
- Remaining xfails: `ok_vec_ops` (`ISS-586`), `ok_main_forms` (`ISS-583`),
  `ok_reqdispatch` (`ISS-582`) once M6c2/SIR emit_main + dispatch/vec
  emitters land.

### M6c2 — intrinsics, glue, closures, trait objects (in progress)

Merged (`ISS-592` umbrella):

- **Scaffold**:
  - i01/i03 headers `glue.h`, `closure.h`, `vtable.h`, `requires.h` —
    `0501b8e` merged `7012bf5`; `ISS-593/595` closed (verified build +
    hdrcheck).
  - i02 `tests/emit/intrin_cov.sh` + `mk/emit.mk` (`TEST_TARGETS +=
    test-intrin`) — `93cecc7`/`8a8dd88`, merged `dbccb9e`; scaffold gate
    prints `intrin_cov: 276 intrinsics, table not implemented yet (skipping
    coverage; 276 missing)` and exits 0 until a non-extern `intrin_groups`
    table exists, then enforces coverage/missing-emitter failure; matches
    basename/canonical/stem/prelude-unit forms. `ISS-594` closed.
- **Core emitters**:
  - i10 `src/lower/intrin.c` — `intrin_find` sentinel-safe scan of
    `intrin_groups`, `intrin_register_emit` with `IN_COUNT` bounds;
    `7298f17` → `78628c0`; `ISS-596` closed.
  - i11 `src/lower/intrin_alloc.c` + `sir/intrin.def` rows
    `IN_TRY_BOX`, `IN_TRY_BOX_ZEROED`, `IN_UNBOX` — six `IntrinEmitFn`
    emitters (`intrin_alloc_box/box_zeroed/try_box/try_box_zeroed/free/
    unbox`); `8b8bea1` → `fae2cf4`; `ISS-597` closed.
  - i12 `src/lower/intrin_mem.c` (swap/replace/take/volatile_read/write/
    get_unchecked(_mut)) and i13 `src/lower/intrin_trap.c`
    (trap/unreachable/sizeof/alignof) — `dc50479` → `34ec4e6`;
    `ISS-598/599` closed.
  - i14–i19: `intrin_int_checked.c`, `_sat.c`, `_wrap.c`, `_bits.c`,
    `_misc.c`, `intrin_conv.c` — `2c40fdf` → `d1e2ae1`, then review fix
    `e6012d8` → `f9ed8a8`: duplicate `intrin_int_abs_diff`/
    `intrin_int_checked_pow` removed; trap site/kind fixes; MIN/-1 and
    MIN%-1 handling; saturating/checked shift fixes; bits width/endian fixes;
    pow/isqrt traps; `ISS-600..605` closed. Residual **ISS-748**: plain-enum
    `from_int` switch gap and signed-shift well-definedness, plus i40/i41
    wiring.
- **Verification at merge**: `make -C compiler -j8`, `hdrcheck`, full
  `test-unit`, `qcheck` pass; no duplicate `intrin_` symbols in
  `libcomp.a`.

Remaining M6c2:

- Code tasks **i20–i41** (`ISS-606..619`): `glue.c`, `glue_emit.c`,
  `emit_stmt_drop.c`, `closure_ty.c`, `closure_emit.c`, `vtable.c`,
  `dyn_emit.c`, `requires.c`, `emit_foreign.c`/`emit_main.c`,
  `intrin_asm.c`, `std/setjmp.sc` + `intrin_setjmp.c`, `intrin_vec.c`,
  `intrin_tab.c` (group table), `emit_unit.c` hook wiring.
- Tests **i50–i70** (`ISS-620..631`): exhaustive integer methods u8/i8,
  box/free, drops/defer, closures, dyn, option/result, traps, nested
  generics, setjmp, packed/align/asm, vec methods, intrinsics review.
- Remaining c50–c64 carry/xfail tests: `ok_vec_ops` (i31/vec),
  `ok_main_forms` (emit_main), `ok_reqdispatch` (dispatch/Iterator).

### M6d2 / M6e / Tier-3

- **M6d2** (`ISS-220` umbrella; `ISS-246..257` open): unit pipeline,
  FILE.sci staleness/`--force`, `sumry_emit.c`, full SCI round-trip tests,
  summary/bindings, two-unit/generic/laws_hash tests, final review.
- **M6e** (`ISS-632..649`): cat/matrix runners, error-code fixtures, trap
  messages/names, Q158 config, fp flags, diff runner, `docs/lowering.md`,
  `spec-issues.md`, norestrict, reviews.
- **Tier-3**: `ISS-708` restrict aliasing contract, `ISS-709` setjmp
  auto-volatile/E407, `ISS-710` shared goto cleanup ladders for defer.
- **ext-tests / stdlib-v2 carries**: `ISS-711..746`.

## Completed branch: ISS-749 (`safec build` runtime/SIR path)

Merged as master `c44ad62` (branch commit `34b619a`, rebased onto master
`87d7743`; includes t50 commit `26914d6`). Worktree
`safec-wt-m6-749` and the rewritten `safec-m6-t50` branch were removed.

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
  runtime `safec_base.h` additions.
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

Known current expected emit results on master `c44ad62`: c50-c54, c55,
c56, c57 (`ok_names`/`ok_foreign`), c59, c60, c62, c63, c64 pass; remaining
xfail are `ok_main_forms` (c57, `ISS-583`), `ok_reqdispatch` (c58,
`ISS-582`), and `ok_vec_ops` (c61, `ISS-586`). Parallel M8/M9/M10 have their
own status in `compiler/docs/m{8,9,10}-progress.md` and tracker issues
`ISS-750..757` (`ISS-755` closed).

## Open issue map

- **M6c1**: `ISS-540` umbrella; `582/583` (c58/main_forms xfail); `586`
  (c61 ok_vec_ops xfail); `590` (c70 review); `747` (c71 include/accessor
  follow-up). `ISS-575..579` and `588` closed.
- **M6c2**: `ISS-592` umbrella; `606..619` code i20–i41; `620..631` tests
  i50–i70; `748` integer carry.
- **M6d2**: `ISS-220`, `246..257`.
- **M6e**: `ISS-632..649`.
- **Tier-3**: `ISS-708..710`; ext-tests/CB: `ISS-711..746`.
- **Closed by ISS-749**: `ISS-749`, `ISS-575..579`, `ISS-588`.
- **Parallel milestones**: `ISS-750` (M7 remaining), `ISS-751/752` (M8),
  `ISS-753` (M9), `ISS-754`, `ISS-756/757` (M10; `ISS-755` closed).
