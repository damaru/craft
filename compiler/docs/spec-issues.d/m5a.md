# M5a spec-issues fragment (ISS-383)

Findings and decisions of the M5a SIR/builder/dump stage
(`docs/plans/compiler-m5-sir-borrowck.md`, tasks a01-a58 and a60).
`e60` merges this fragment into `compiler/docs/spec-issues.md`; entry
numbers are local to this fragment until that merge. The latest allocated
number in the shared log is SI-075 (`m5b.md`); this fragment continues from
SI-086 (see `m5c.md` for SI-076..SI-085).

## SI-086. M5a stage review: exit criteria and verified tests (ISS-383)

Status: decided 2026-12-17

Spec: `compiler/docs/sir.md`; plan Design "Position in the pipeline",
"Builder rules", "The M7 event interface", "Handoff to M6"; stage M5a exit.

Stage exit criteria status:

- **Every function of every `tests/sir` case lowers, verifies and dumps to
  its golden** — satisfied: `sh compiler/tests/run.sh sir` reports 32
  passed, 0 failed (the a52-a58 suites cover straight/control/exits/defer/
  calls/assign/diverge/generic/global, and every `.sc` has its `.sir`
  golden).
- **The passes after the build are stubs** — true when a58 landed; at this
  review (base `118bea7`) M5b's diverge/moves/elab/explain and M5d's
  unsafe/goto/facts have replaced their stubs, M5c's `regions_run` and
  `conflict_run` and M5d's `sendsync_run`/`gcroots_run`/`unit_checks`/
  `ssapi` stubs remain as the plan's staged boundary requires.
- **`safec --check --dump-sir` works on the grammar-valid subset M3 types**
  — satisfied for the typed subset exercised by `tests/sir` (mode
  `borrowck`; runner uses `safec --check --dump-sir` and compares the
  golden).
- **No `docs/plans` references in `compiler/src/` or `compiler/tests/`** —
  verified with a grep over both trees (no matches).

Tests run at review time (branch `safec-m5-c50`, base `118bea7`):

- `make -C compiler -j8 build` — pass.
- `make -C compiler hdrcheck` — pass.
- `make -C compiler test-unit -j8` — 168 passed, 0 failed (includes
  `test_sir_body`, `test_sir_dump`, `test_sir_hdrs`, `test_sir_closure`,
  `test_m5d_goto`, `test_m5d_facts`, all `test_chk_*`).
- `sh compiler/tests/run.sh sir` — 32 passed, 0 failed.
- `sh compiler/tests/run.sh ownership` — 44 passed, 0 failed.
- `sh compiler/tests/run.sh -j 8` (full baseline, final run) — 1253
  passed, 39 failed, 0 skipped, 0 xfail (see SI-091; not tackled by this
  review; an earlier run reported 1252/40 because of a transient
  `native/ok_bounds` script failure).
- The full `make -C compiler test` (which also runs test-cli and fragment
  tests) was not run in this review; the conformance baseline above is not
  green because of pre-existing debt.

## SI-087. User `Iterator`/`IntoIter` `for` silently lowers no loop body (ISS-383; Q85, Q185)

Status: open (M3/M5 boundary gap)

Spec: `spec/language.md` §8.5, Q85, Q185; `compiler/docs/sir.md` "Builder
rules" (`for` row).

Reading implemented: M3's `sugar_for.c` types a `for x in e` over a user
`Iterator(I, T)` or `IntoIter(C, I)` + `Iterator(I, T)` type and keeps it
as `HS_FOR` with `NK_FOR_IN`. The M5a builder `build_expr.c` dispatches
`HS_FOR` + `NK_FOR_IN` to `bld_for`, and `bld_for`'s `for_elem` only
handles built-in ranges, arrays, slices, `slice_mut` and `str`: for any
other iterable type it returns immediately (`build_for.c` line 423,
"user Iterator/IntoIter protocol"). No loop blocks, no `next()` calls and
no body are emitted; the function's remaining statements continue as if
the loop were not written.

Observed with a small probe (a `for x in it` over a `struct It` with an
`Iterator(It, i32)` satisfaction): `safec --check --dump-sir` exited 0 and
`main`'s SIR contained no loop, no `next` call and no body. The existing
`tests/generics/ok_for_*.sc` fixtures are check-only and do not dump SIR,
so this silent omission is not caught by them. Implementing the protocol
loop is not a small fix; it belongs with the protocol lowering (M4/M5e or
a follow-up SIR task). Until then, a user `for` loop has no SIR semantics.

## SI-088. `defer (e)` lowering workarounds and known gaps (ISS-383; Q79, Q81)

Status: open (sirbuild.h interface gaps)

Spec: `spec/control-flow.md` §1; `spec/borrow-checker.md` §10.3, §10.4
(Q79/Q81), §10.12 phase 1; `compiler/docs/sir.md` "Statements".

Reading implemented in `build_defer.c` (a30), with the workarounds recorded
in its header:

1. `BldScope.defers` stores only `const HirBlock *`, so an error-defer bit
   and its binder have no slot. `bld_defer` registers a private
   `ErrDeferBlock` (whose first member is the `HirBlock`) with a sentinel
   scope kind `DEFER_ERR_SCOPE_KIND` (real M2 scope kinds are small
   non-negative integers; the SIR builder never reads `HirBlock.scope`);
   `bld_defer_copy` recognizes it. A plain `defer` registers `s->then`.
2. `bld_defer_copy` is not told which exit edge it is lowering for and
   `sirbuild.h` has no `bld_defer_is_err` predicate, so the run-time tag
   switch (`SW_DEFER_ERR` on `_0`'s discriminant) is emitted on **every**
   copy of a `defer (e)`, including fall-through, `break`, `continue` and
   `goto` edges. Per `control-flow.md` §1 it must run only on `return`/`?`
   edges; on other edges `_0` is not the value being returned. `bld_exit`
   must skip the body on non-return edges (or the header must pass the
   `BldExitKind`/predicate).
3. `TyView` has neither a discriminant/tag type accessor nor a borrow-type
   constructor. `sir_verify` requires a non-NULL type on every rvalue and
   operand, so the discriminant read and switch operand borrow an existing
   no-drop scalar local's type when present and otherwise use the result
   enum type; the discriminant scratch local falls back to a NULL type so a
   drop-bearing enum is not made a drop owner. `build_match.c` needs the
   same tag type for enum decisions; a `TyView` tag hook resolves both.
4. The front end does not declare the `defer (e)` binder `e` in the body
   scope (M2/M3 reports E200 on a use of `e`), so `bld_defer_copy` emits the
   binding only when the front end has put a `DK_LOCAL` named `e` in the
   block's scope (typed `ref(_, E)`). The tag switch itself does not depend
   on it. The `e` borrow uses `LV_USER` (no defer-specific loan flavor
   exists); it is formed inside the copy so its loan lives only during the
   body (Q79: no loan at the `defer` statement).

Covered by the `tests/sir/ok_defer_lifo.sir`, `ok_defer_nested.sir` and
`ok_defer_err.sir` goldens and the M5b ownership defer fixtures; the
error-defer edge restriction remains an open M5a header gap.

## SI-089. Builder placeholders for constructs without SIR kinds (ISS-383; §7.1, Q146, §7.5)

Status: decided 2026-12-17 (M6/M7 follow-up)

Spec: `spec/language.md` §7.1/Q146, §7.5; `spec/borrow-checker.md` §10.4;
`compiler/docs/sir.md` "Rvalues"/"Places".

Reading implemented (recorded in the a35/a21/a32 headers):

- **`HK_VIEW` (range-index slice/str view)** has no SIR rvalue, builder or
  place representation. `build_expr.c` evaluates the base place and both
  bounds for their side effects and records an opaque constant of the view
  type, preserving the `HK_VIEW` node in `SirOrigin.hexpr` for M6.
- **Non-place item designator** (function or method used as a value) has
  no SIR rvalue; it lowers to an opaque constant of the function type with
  the designator in the origin.
- **`sizeof`/`alignof` in run-time position** lower to an opaque constant
  of type `usize` (`SO_CONST` with `k == NULL`); no TyView query reports
  layout. M6 lowers the concrete value from the origin.
- **Raw-pointer indexing** cannot carry an offset in `PJ_INDEX` while
  keeping `p[k]` out of the constant-index disjointness rule, so it is
  lowered to the loan place `*p` (`borrow-checker.md` §10.4: loan rules
  are those of `*p`) and the key is evaluated only for side effects.
- **Constant-index dump spelling**: `place.c` encodes a compile-time index
  as `PJ_INDEX` with `key == SIR_NONE` and `idx == K` (ISS-706);
  `dump.c` prints `[*]` for `key == SIR_NONE`, i.e. a constant index dumps
  as `[*]` and a run-time key as `[_k]`. This is the opposite of the
  intuitive spelling; the comment in `build_place.c` records it and the
  goldens encode the current output. Changing it is an M6/dump follow-up
  touching every golden with an index.
- **Place-forming calls and assignment order**: `build_assign.c` evaluates
  place operands, then the RHS, then the place-forming call, and has a
  `deferred_fallback` path for residual unsupported spines that lowers the
  target after the RHS. M3/M4 index desugaring is expected to eliminate
  those spines; the fallback keeps SIR valid when it is reached.

## SI-090. Builder interface workarounds around the a02 `sirbuild.h` (ISS-383)

Status: decided 2026-12-17 (header is frozen; workarounds documented)

Spec: plan Interface `src/sir/sirbuild.h`, D2 (shared scaffold headers are
not edited by code tasks); `compiler/docs/sir.md`.

Reading implemented:

- **No `in_unsafe` bit on `Bld`.** `build_ctrl.c` records the statement
  and block ranges emitted while lowering an `unsafe` block and stamps
  `SF_UNSAFE` on their statements and terminators afterwards, skipping the
  `ST_UNSAFE_BEGIN`/`ST_UNSAFE_END` markers. `build_call.c` leaves the
  `SF_UNSAFE` flag of call terminators 0 for the same reason; the M5d
  unsafe pass must therefore treat the marker ranges as the unsafe region
  (it does — `tests/unsafe` 28/28 in the full baseline).
- **No goto label table / scope serial on `Bld`.** `build_goto.c` reuses
  `Bld.labels` for label targets and a reserved key for its serial, and
  borrows `BldScope.brk` on non-loop scopes. `build_scope.c` exposes no
  "leave scope without popping" primitive, so the snapshot exit sequence
  repeats drop/retire order and reads the scope-depth tag stored in the
  high bits of `SirLocalDecl.flags` (bits 10..15) and the retired bit
  (bit 7) of `SirLocalDecl.scope_kind`.
- **M3 does not resolve `goto` labels or reject undefined labels.** An
  unresolved forward label leaves the placeholder trap and produces no
  diagnostic; a later sema pass should resolve labels (break/continue
  labels are resolved already).
- **Guard by-value binding type.** `TyView` has no borrow-type constructor;
  `build_pat.c` gives a by-value guard binder a copy for `Copy` parts or an
  `LV_GUARD` shared loan, and `build_match.c` enforces Q124 with a
  block-scan (SI-071 in `m5b.md` covers the open M3/TyView fix).
- **Closure captures (M5d d10).** Borrow captures use `ref(_, V)`/`mut(_,
  V)` uniformly; the Q122 reborrow/deref-borrow shapes of capturing an
  `own`/`gc`/`mut`/`ref` variable are a known gap (the HIR still refers to
  the variable with its declared type). The child closure signature is
  built from its function type and has no region slots filled
  (`build_closure.c`), which is an M5c/M5d boundary note.
- **Match tag type.** `build_match.c` uses the same scratch-type workaround
  as `build_defer.c` for enum discriminants (no TyView tag accessor).

## SI-091. M5a stage conformance baseline at 118bea7 (ISS-383)

Status: decided 2026-12-17 (pre-existing debt; not addressed here)

Spec: `compiler/docs/testing.md`; SI-075 (`m5b.md`) baseline; issue
ISS-406/ISS-430.

Reading implemented: the full conformance run
`sh compiler/tests/run.sh -j 8` at base `118bea7` reports **1253 passed,
39 failed, 0 skipped, 0 xfail** in the final run (per-area: `sir` 32/32,
`ownership` 44/44, `borrow` 14/14, `unsafe` 28/28; the remaining failures
are outside those areas). An earlier full run reported 1252 passed, 40
failed: the only difference was `native/ok_bounds` (`safec build` script),
which passed on the rerun and in the isolated `native` area (58/58); it is
a parallel-run timing/build flake, not a semantic failure.

33 of the 39 failures are exactly the pre-existing M5a/M4 debt listed in
`m5b.md` SI-075 (`aggregates/ok_array`, `builtins/ok_from_int`,
`demand/*` 3, `generics/*` 14, `goldens/ok_aggregates_ok_array`, `meta/*`
6, `methods/ok_str_result`, `quote/g_foreach_hand`, `quote/g_foreach`,
`scripts/ok_map_check`, `stdlib/ok_std_user_error`,
`typeof/ok_local_const_array_len`, `types/ok_rec_adt_indirect`).

6 additional deterministic failures appeared after `m5b.md` was written,
all caused by M5d's `unsafe_run` (d14, merged in `118bea7`) reporting
**E400** on foreign and raw-pointer calls in tests that do not wrap them
in `unsafe`: `cinclude/g_cinclude_unqualified_skips_free`,
`cinclude/g_use_c_cinclude`, `quote/g_print`, `quote/g_print_types`,
`quote/ok_expr_macro`, `resolve/ok_unsafe_foreign`. They report "calling
an `unsafe` or foreign function requires `unsafe`" or "reinterpreting
memory through a pointer cast requires `unsafe`". These are outside
M5a/M5c scope and are left to the agent that owns M5a conformance debt.

## SI-092. M5a remaining gaps and pending integration (ISS-383)

Status: open

Spec: plan stages M5a-M5e; `compiler/docs/sir.md`.

- **User `Iterator`/`IntoIter` `for`** silently emits no body (SI-087).
- **`defer (e)`** tag switch fires on every exit edge and binder handling
  depends on front-end scope plumbing (SI-088).
- **Opaque SIR values** for `HK_VIEW`, item designators, `sizeof`/`alignof`
  and raw-pointer index places need M6 lowering (SI-089).
- **Frozen-header workarounds** (unsafe bits, goto table/serial, guard
  borrow type, match/defer tag type, closure capture shapes, closure child
  signature slots) remain until the headers and TyView are extended
  (SI-090).
- **Remaining stubs** at this review: `regions_run`/`conflict_run` (M5e
  e13/e15), `sendsync_run` (d17), `gcroots_run` (d18), `unit_checks` (e22)
  and `stub_ssapi.c` (d16); facts replay lives in `facts.c` rather than the
  planned e21 `facts_state.c` (see `m5c.md` SI-080).
- **Pass order comment**: `check_fn.c` runs registered passes in three
  phases (`CP_AFTER_ELAB`, `CP_AFTER_CONFLICT`, `CP_AFTER_UNSAFE`); the
  `check.h` header comment was updated to match (the plan diagram lists
  only one registered-pass slot).
- **Full `make -C compiler test`** and the CLI/fragment suites were not
  re-run in this review; the conformance baseline remains red for the
  pre-existing failures in SI-091.
- Stale-comment fixes made during review: `build_expr.c`/`build_call.c`
  now state that the closure, goto and intrinsic-table accessors are
  implemented in their own files; `check.h` states the three registered
  pass phases and actual `check_fn` order.
