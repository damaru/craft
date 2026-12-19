# M6 C99 Emission, Build & Runtime — Progress Report

Tracking state: `master` at `75b093f` (2026-12-19). Reference plan:
`docs/plans/compiler-m6-emit-build.md`. Parallel M7/M8/M9/M10 work is
described in `compiler/docs/m7-progress.md`, `m8-progress.md`,
`m9-progress.md`, and `m10-progress.md`; preserve those master commits on
rebase/merge.

## Stage Status Overview

| Stage | Scope | Status | Verification |
|---|---|---|---|
| **M6a** | Target configuration, layout model, C compiler driver | **Complete** | `ISS-129` closed; build/hdrcheck/driver tests pass |
| **M6b** | C writer, names, mangling, checks/helpers, emitter foundations | **Complete** | `ISS-133` closed; unit/emit foundations pass |
| **M6r1** | `libsafec` core: headers, trap, platform, mem, minimal single binding, runtime docs/tests | **Complete** | `ISS-490..507` closed; `make`, `hdrcheck`, `test-rt-core` pass |
| **M6r2** | POSIX and `stdc` OS bindings, wake/signals, fs/proc/net/time, runtime tests/docs, s50 review | **Complete** | `ISS-508..539` closed; build/hdrcheck + `test-rt-os`/`test-rt` pass; s50 review merged `4c0c088` |
| **M6d1** | Driver build/link interfaces, CC invocation/diagnostics, SCI sections, build plan/run, link set/init/checks/run, report/commands/summary | **Complete** | `ISS-221..245` closed; build/hdrcheck/unit + `test-build` 17/0 pass |
| **M6c1** | Monomorphiser, dispatch, C types, names, constants, SIR emission, compile glue, emit tests/reviews | **Code complete; tests/reviews partial** | `ISS-541..574` closed; `c71` review merged; `t60`/`t55` merged (`17eaab3`, `ed64b0b`); `t50` pending `ISS-749`; `c70` pending |
| **M6c2** | Intrinsics, drop glue, closures, trait objects, requires, foreign, main, setjmp, vec methods, review | **In progress** | `i01..i03`, `i10..i19` merged (`ISS-593..596`, `597..605` closed); `i20..i41` and tests pending |
| **M6d2** | Unit pipeline, FILE.sci staleness, summaries | **Not started** | `ISS-220` umbrella; `ISS-246..257` open |
| **M6e** | Conformance cat/matrix, error codes, Q rows, docs, with/without restrict | **Not started** | `ISS-632..649` open; waits on M6c2 and M6d2 |
| **Tier-3 M6** | restrict aliasing contract (708), setjmp auto-volatile/E407 (709), shared goto cleanup ladders (710) | **Pending** | `ISS-708..710` open |
| **ISS-749** | Wire `safec build` through SIR lowering + M6r1 runtime instead of legacy `emit_unit`/`libsafec.a` | **In progress, unmerged** | Worktree `safec-wt-m6-749`, branch `safec-m6-749` (base `e816b7d`; uncommitted changes); hold on merging |

Latest M6-verified state at `ed64b0b`/`dbccb9e` (before parallel M8/M9/M10
master commits): `make -C compiler -j8`, `hdrcheck`, full `test-unit`,
`qcheck`, `test-build` (17/0) pass; `tests/run.sh emit` is 9 pass / 4 xfail
(see below). CLI was 93/0 at the c40/c41 code merge. Re-verify current master
after rebasing branches because parallel commits have advanced beyond the M6
merge point.

## Completed Work

### M6a / M6b — target, layout, C compiler driver, emission foundations

- Target configuration, layout model and C-compiler driver (`src/sema/tcfg.*`,
  `src/lower/layout.*`, `src/lower/cint.*`, `src/driver/target.*` /
  `ccflags`, `ccprobe`, `ccrun`, driver options, `docs/target-format.md`).
- C writer, mangling, reserved names, layout checks and helper emission
  (`cwriter.*`, `mangle.*`, `cnames.*`, `cconst.*`, `chelp*.*`).
- Native slice foundations remain in `emit_expr.c`, `emit_type.c`,
  `emit_item.c` etc.; the M6c1 SIR emitter coexists until `safec build` is
  switched over (ISS-749).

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
- Caveat: `cmd_build.c` still calls the legacy `emit_unit`/`emit_unit_c`
  path and monolithic `libsafec.a`; `build_run.c`/`build_plan.c` exist but
  are not yet driving `cmd_build` (ISS-749).

### M6c1 — SIR lowering and C emission (code complete; tests partial)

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
- Post-merge fixes from t60: per-body local C-name cache in `emit_int.h`/
  `emit_fn.c`; `em_type_name`/`em_type_decl` in `emit_operand.c` used across
  SIR emitters (ADT/wrapper/vec type spelling); Held temp `(void)` cast;
  `test_lw_emit_rv` const-ref cast expectation corrected to
  `const int32_t *`; obsolete c17 `restrict_param`/`emit_fn_attrs` stubs
  removed from `test_lw_emit_fn`/`test_lw_emit_rv`.

Tests/reviews merged so far:

- **t60 — c60–c64** (`ad29399` → rebased `897f261`; final `f5c0c7c`; merged
  `17eaab3`):
  - c60 `ok_restrict.sc` PASS (`// q: Q201`)
  - c61 `ok_vec_ops.sc` XFAIL (`q: Q202`; vec methods/`i31` + native emitter;
    pure lane-wise operators lower/compile in SIR in both `portable` and
    `simd=vector_size`)
  - c62 `ok_attrs.sc` PASS (`q: Q204`; `test_lw_attrs.c` extended with
    GNU/MSVC/clang family table)
  - c63 `ok_held.sc` XFAIL (`q: Q205`; native emitter still emits Held field;
    SIR ctype already omits Held)
  - c64 `tests/build/fp_relax/*` PASS 9/9; wired into `tests/build/run.sh`
    (`q: Q203`; contract/reassoc/strict flags, report, strict C file, SCI
    hash)
  - Closed `ISS-585/587/589`; `ISS-586/588` remain open xfail carries.
- **t55 — c55–c59** (`deba281` → rebased `a1f4fe1`; merged `ed64b0b`):
  - c55 `ok_enum_match.sc`, `ok_tuple.sc` PASS (`q: Q50`)
  - c56 `ok_const_static.sc`, `ok_float_const.sc` PASS (`q: Q155 Q161`,
    values; legacy nonfinite text via division remains a legacy-build note)
  - c57 `ok_names.sc`, `ok_foreign.sc` PASS; `ok_main_forms.sc` XFAIL (legacy
    build rejects argc/argv main; SIR emit_main pending) (`q: Q70 Q148`)
  - c58 `ok_reqdispatch.sc` XFAIL (check passes; legacy build lacks SIR
    generic/where/Iterator lowering) (`q: Q71`)
  - c59 `ok_enum_repr.sc` + `tests/build/enum_cabi` PASS (`q: Q200`; C ABI
    cross-check); also fixed `NF_EXPORT` → `DF_EXPORT_C` exact C names in
    `sema/hir_build_fn.c` and `lower/emit_expr.c`
  - Closed `ISS-580/581/584`; `ISS-582/583` remain open xfail carries.
- **c71 review** (`108e530` → merged `fd344a8`, `ISS-591` closed):
  - Report `docs/reviews/m6c1-view.md`; 243 `lv_*` accessors; found 13
    `src/lower/*.c` direct `sema/hir.h` includes, 2 non-view headers, and
    accessor gaps. Follow-up filed as **ISS-747**.
- **t50 — c50–c54** (`8ccb457`, branch `safec-m6-t50`, worktree
  `safec-wt-m6-t50`; **unmerged** pending ISS-749):
  - Fixtures `ok_int_wrap.sc/.out`, `ok_div_shift_cast.sc`, `trap_div0.sc`,
    `trap_div_min.sc`, `trap_shift.sc`, `trap_f2i.sc`, `trap_char_cast.sc`,
    `ok_struct_array.sc`, `ok_zero_len.sc`, `ok_slice_str.sc`,
    `trap_bounds.sc`, `trap_bounds_neg.sc`, plus `tests/lib/mode.sh` real
    compile/run modes (`safec compile --out-dir --strict-c`; `safec build
    --out-dir -o --strict-c`).
  - Targeted validation: only `ok_div_shift_cast` and `ok_slice_str` pass;
    other 10 fail because `safec build` is still legacy (strict-C duplicate
    typedefs/`_Alignof`, zero-len E600-slice, old trap runtime/format).
  - Blocked by **ISS-749**; `ISS-575..579` remain open.

Pending M6c1 items:

- Merge t50 after ISS-749; remove its blockers.
- **c70** emitted-C review under GCC and Clang `-Wall -Wextra -pedantic
  -Werror -O2` and lowering-rule comparison (`ISS-590`).
- **ISS-747** view.h include/accessor cleanup.
- Resolve xfails `ok_vec_ops` (ISS-586), `ok_held` (ISS-588),
  `ok_main_forms` (ISS-583), `ok_reqdispatch` (ISS-582) once M6c2/SIR
  build wiring lands.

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
- Resolve c50–c64 carry/xfail tests when the SIR build path lands.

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

## In-progress branch: ISS-749 (`safec build` runtime/SIR path)

Worktree `/home/damaru/Projects/safec-wt-m6-749`, branch `safec-m6-749`,
base `e816b7d` (merge of t50 fixtures onto M6c1/master before parallel
M8/M9/M10 commits). **Uncommitted** at the time of this report (parallel
work on master `75b093f` must be preserved; rebase before merge; hold on
merging until instructed).

Observed modified files in the worktree include:

- `runtime/include/safec_base.h`
- `src/check/check.h`, `src/check/check_fn.c`
- `src/driver/build.h`, `build_plan.c`, `build_run.c`, `cmd_build.c`,
  `lchk_cnames.c`, `lchk_prelude.c`, `link_run.c`, `unit_pipe.c/.h`
- `src/lower/chelp_shift.c`, `consts.c`, `ctype.c`, `ctype_agg.c`,
  `emit_call.c`, `emit_fn.c`, `emit_int.h`, `emit_operand.c`,
  `emit_stmts`/`emit_places`/etc. (plus other lower files; see `git status`
  in the worktree)

Goal: wire `safec build` through `build_plan`/`build_run`/`unit_compile`
and the M6r1 `libsc_*` runtime (trap/platform/mem/thread/os archives) rather
than legacy `emit_unit`/`monolithic libsafec.a`; fix Q160 trap text and
c50–c54 strict-C/zero-length blockers; validate t50 fixtures and existing
build/CLI/conformance tests; preserve parallel M7–M10 master commits.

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

Known current expected emit results on the merged M6 branch: c60/c62/c64 and
c55/c56/c57(partial)/c59 pass; c61/c63/c57-main_forms/c58-reqdispatch are
xfail pending M6c2/build wiring; t50 c50-c54 await ISS-749. Parallel M8/M9/M10
have their own status in `compiler/docs/m{8,9,10}-progress.md` and new tracker
issues `ISS-750..757`.

## Open issue map

- **M6c1**: `ISS-540` umbrella; `575..579` (t50); `582/583` (c58/main_forms
  xfail); `586/588` (c61/c63 xfail); `590` (c70 review); `747` (c71
  include/accessor follow-up).
- **M6c2**: `ISS-592` umbrella; `606..619` code i20–i41; `620..631` tests
  i50–i70; `748` integer carry.
- **M6d2**: `ISS-220`, `246..257`.
- **M6e**: `ISS-632..649`.
- **Tier-3**: `ISS-708..710`; ext-tests/CB: `ISS-711..746`.
- **High-priority active fix**: `ISS-749` (safec build legacy path; branch
  `safec-m6-749` in worktree `safec-wt-m6-749`).
- **Parallel milestones**: `ISS-750` (M7 remaining), `ISS-751/752` (M8),
  `ISS-753` (M9), `ISS-754..757` (M10).
