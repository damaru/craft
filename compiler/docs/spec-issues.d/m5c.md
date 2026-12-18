# M5c spec-issues fragment (ISS-430)

Findings and decisions of the M5c region-machinery stage
(`docs/plans/compiler-m5-sir-borrowck.md`, tasks c10-c31 and c40-c50).
`e60` merges this fragment into `compiler/docs/spec-issues.md`; entry
numbers are local to this fragment until that merge (continuing from the
latest allocated number, SI-075).

## SI-076. Loan region mapping is the destination local's slot-0 variable (ISS-430; §10.6, §10.12)

Status: decided 2026-12-17 (with an open destination-shape assumption)

Spec: `spec/borrow-checker.md` §10.6, §10.12 phase 4;
`compiler/docs/sir.md` "Region inference" item 7.

Reading implemented: `RegionCx` has no per-loan map. `loanscope.c` recovers
the region of a loan `l` by finding the `ST_ASSIGN` whose rvalue is
`RV_REF` with `rv->loan == l` and taking the slot-0 region variable of its
destination place's root local (`build_lvar`, `loan_region_var`,
`dst_place_var`). `slot0_var` maps a static first slot to variable 0 and a
named lifetime slot to its universal variable (`1 + id`); an elided slot
uses `local_var0[local]`. This matches every builder-produced borrow:
`build_borrow.c`, `build_call.c`, `build_closure.c`, `build_for.c`,
`build_defer.c` and `build_pat.c` all assign `RV_REF` into a fresh borrow
temporary or binding local whose first canonical slot is the loan's region.

Assumptions / gaps:

- The mapping takes slot 0 of the root local and ignores place projections.
  If a future builder assigns an `RV_REF` directly into a field or another
  slot of an aggregate local (slot index > 0), the loan would be mapped to
  the wrong region. Today no builder does so; a per-loan `RVar` table in
  `RegionCx` would remove the assumption.
- An `RV_REF` whose destination local has no region slot (notably a
  by-value guard binding in `build_pat.c`, SI-071, whose loan is
  `LV_GUARD`) maps to `SIR_NONE`; `region_has` then treats the loan as in
  scope at every point (conservative). This is compatible with Q124's guard
  rule but is not region-precise.
- The lookup is linear in the number of blocks and statements per loan;
  `build_lvar` is O(statements) once per `loanflow_compute`, while
  `loan_region_var` inside `loan_in_scope` re-scans the body on every
  query. Fine for the unit-sized bodies of M5; e33's stress test should
  measure it.

## SI-077. Loan points and immediate-loan activation (ISS-430; §10.4, §10.12)

Status: decided 2026-12-17

Spec: `spec/borrow-checker.md` §10.4, §10.12 phase 4; Q81;
`compiler/docs/sir.md` "Region inference" item 7 and "Terminators".

Reading implemented: `loanflow_compute` first resets `reserve`/`activate`
to `SIR_NONE` and fills them from the final `sir_number` numbering:

- `reserve` is the `RV_REF` statement's own point (`block.first + si`, the
  state before the statement executes);
- a two-phase loan (`SB_MUT_2PHASE` or `two_phase != 0`) gets `activate` at
  the `TM_CALL` terminator whose `activate[]` first lists it
  (`block.first + nstmt`); a reserved loan never activated keeps
  `activate == SIR_NONE`;
- an immediate loan has `activate == reserve`, i.e. both at its creating
  `RV_REF` statement point.

The flow sets a loan's in-scope bit after its `RV_REF` statement, sets the
active bit immediately for a non-two-phase loan, and sets it at the call
terminator for a two-phase loan (only if still in scope). A block entry
state is the state before the block's first point executes;
`loan_in_scope(rcx, lf, l, pt)` therefore reports whether the loan is in
scope *before* point `pt` executes.

Consequences: an immediate Mut loan's `FEV_MUT_LOAN` event and its
`activate` point are the creating statement point, consistent with
`facts.c`'s event scan; a two-phase loan's event is the call terminator as
Design requires. `loan_in_scope` replays only in-scope (not active) bits, so
e15 must consult `LoanFlow.active_entry` or replay activation itself when
it needs "is this reserved/activated loan active at `pt`"; there is no
public `loan_active_at` API yet.

## SI-078. Loan flow is a may-analysis with entry-only bitsets (ISS-430; §10.4, §10.12)

Status: decided 2026-12-17 (with an e15 interface note)

Spec: `spec/borrow-checker.md` §10.4, §10.12 phase 4;
`compiler/docs/sir.md` "Region inference" item 7.

Reading implemented: the forward dataflow over loan bitsets joins block
entries with bitwise OR, so a loan is in scope at a point if some path from
its creation that stays inside its solved region reaches the point without
being killed. A `PJ_DEREF`-prefixed assignment to a prefix of the loan's
place kills the loan and clears its active bit. The result is filtered by
the solved region value at every statement successor point and at each
successor's first point. This is what accepts
`r = &a; use(r); r = &b; ^a; use(r)` and makes a loan escaping across a
loop back-edge live on the back-edge path.

Notes:

- `LoanFlow` stores only the block-entry `in_scope_entry` and
  `active_entry` bitsets. `loan_in_scope` replays a single loan through
  one block; there is no per-point query for the active bit and no API that
  returns the in-scope set at a point. e15 may use the entry bitsets plus
  replay or add a helper; e12/e21 may need the same.
- Union at joins is deliberately a may-analysis; conflict checks must treat
  "in scope on any path" as a conflict candidate, and diagnostics name the
  path/provenance rather than an intersection.

## SI-079. `region_explain` is a greedy first-cause walk, not a proof chain (ISS-430; §10.5, §10.12)

Status: decided 2026-12-17

Spec: `spec/borrow-checker.md` §10.5, §10.12 phase 3;
`compiler/docs/sir.md` "Region inference" item 9.

Reading implemented: `region_explain(rcx, var, elem, id, diags)` walks
`RegionCx.cons` backwards from `var`, taking at each step the first
constraint (in recorded constraint order) whose `longer` is the current
variable, whose `shorter` already contains `elem` in the final solved
`val`, and whose `shorter` has not been visited. It stops at the variable
that has no such incoming constraint and prints the notes from that seed
outwards with each constraint's `reason` and source point, plus a seed note
(live local/point, universal lifetime/end marker, or `static`).

Limitations, accepted for M5 diagnostics:

- The walk is greedy and does not search for a shortest or unique chain.
  With multiple incoming constraints or a cycle it can reach a variable
  that still has an explanation but whose alternate incoming path was
  already visited; that variable is then described as a seed. The chain is
  therefore a valid derivation under the recorded `val`/`cons` for the
  common case, but not a guaranteed certificate.
- It ignores variance direction: it uses only solved containments, so it is
  sound as an explanation of containment but does not by itself prove that
  a particular variance rule fired.
- It reads the final `val` table and `cons` list, so it is deterministic
  and independent of solver iteration order, as required for diagnostics.
  `test_chk_regsolve.c` covers a linear chain and cycle termination.

## SI-080. Facts replay differs from the loan/region state (ISS-430; §10.12 phase 6)

Status: open (M5d/M5e integration)

Spec: `spec/borrow-checker.md` §10.12 phase 6; `compiler/docs/sir.md`
"--dump-facts"; plan Design "The M7 event interface", row e21.

Reading implemented: `facts.c` (d19) implements not only `facts_build`,
`facts_at`, `facts_body` but also `facts_state`, `facts_loan_live` and
`facts_loop_invalidated`, which the plan assigned to e21 (`facts_state.c`;
that file does not exist). Both state and loan sets are stored per block
entry and replayed by walking the block's statements from the entry.

Divergences found:

- `facts_loan_live` copies `LoanFlow.in_scope_entry[blk]` and replays only
  `RV_REF` creation and deref-prefix kills. It does not re-apply the
  per-point solved-region filter that `loanscope.c` applies, so a loan
  created inside a block can be reported live at later points of the same
  block after its solved region has ended. It also exposes in-scope status
  only; two-phase activation is available only through
  `SirLoanInfo.activate`.
- `facts_state` replays statement transfers only (whole-local assign,
  `SO_MOVE`/`RV_CLOSURE` operands, `ST_FREE`, `DROP_EXPLICIT`,
  `ST_CONSUME`). A call terminator's argument moves and destination write
  are already reflected in the entry state of successor blocks, so queries
  within a block are correct for state *before* each point; a query at a
  call terminator point sees the state before the call's own transfers,
  matching `State[P] before the point executes`.
- `facts_build(NULL, body, NULL, NULL)` is supported (zeroed entry tables,
  empty loan sets) and used by unit tests; it must not be treated as a full
  M7 fact set.

Open: e21 should reconcile facts replay with the loan flow (either replay
the region filter, store per-point loan sets, or document that M7 must
also consult `BodyFacts`/`SirLoanInfo`). No M5c conformance fixture depends
on facts yet.

## SI-081. `sig_alpha_equal` assumes non-region shape equality and pairs >8 free lifetimes by index (ISS-430; Q154, §10.6)

Status: decided 2026-12-17 (with an e22 precondition)

Spec: `spec/borrow-checker.md` §10.6, Q154; `spec/generics.md` (satisfaction
bound functions).

Reading implemented: `sig_alpha_equal(a, b)` compares receiver mode,
`diverges`/`unsafe`, parameter count and lifetime count; every canonical
slot of every parameter and of the result (`SG_STATIC` only with
`SG_STATIC`, `SG_TPARAM` with the same index, `SG_LIFE` under a consistent
bijection of lifetime indices); and exact equality of the declared and
implied outlives-bound sets under that bijection. It rejects subsumption
(`static` in place of a named lifetime, extra/missing bounds) and
out-of-range indices.

Assumptions / limits:

- **Shape precondition.** It compares slot sequences only; it does not
  compare the non-region type shape (element/pointee types, ADT identity,
  tuple/parameter counts, const arguments). Two signatures such as
  `fn(ref(a, i32)) -> ref(a, i32)` and `fn(ref(a, u32)) -> ref(a, u32)` have
  identical slots and compare equal. The caller (`unit_checks`, e22) must
  verify that the two callable types are equal modulo regions before
  calling this function. The c46 tests only exercise hand-built
  `SirSig` slot patterns, not shape mismatches.
- **Free lifetime search.** Lifetimes that appear only in bounds and not in
  a slot type are searched exhaustively up to 8 unmatched parameters; with
  more than 8 they are paired in index order and the bounds checked under
  that pairing. That can reject a signature that has some other valid
  renaming (false negative), and accepts only when the index-order pairing
  itself satisfies the bounds. A signature with >8 lifetime parameters
  occurring only in bounds is therefore treated conservatively.

## SI-082. Requirement-operation elision is tested through the hand-built fallback (ISS-430; Q154, §10.6)

Status: open (M5c/M5d-M4 integration)

Spec: `spec/borrow-checker.md` §10.6, Q154, SI-047; plan c13/c42.

Reading implemented: `sig_elide` handles `DK_REQ_OP` through `src_from_op`:
when a `GenCtx` requirement table is available it looks up the `Req` and
`ReqOp` by declaration, takes `rop->sig` as the `TY_FN`, `rop->self` as
the receiver mode, and the requirement's and operation's declared
`GParam` lifetimes/bounds (`fill_op_lifetimes`); otherwise it falls back to
the operation's own `TY_FN` and the receiver encoded in its first
parameter.

Unit coverage: `test_chk_elide.c::test_requirement_op_elision` builds a
`HirDef` with `kind = DK_REQ_OP` and a bare `TY_FN` while
`CheckCx.gen` points at a zeroed `GenCtx` (empty requirement table), so it
exercises only the fallback path (one elided lifetime, `SG_LIFE`/`SG_TPARAM`
slots, result ambiguity E010). The primary path through real M4 `Req`/
`ReqOp` records — requirement-level lifetime parameters, `rop->self`,
declared bounds, `ast_self_index` — has no unit or conformance test yet.
e22/e60 (or a real requirement-operation fixture) should add one before
relying on Q154 E300 in `unit_checks`.

## SI-083. Drop-Check profile: fixed-point cap and coverage (ISS-430; §10.4, Q192/Q207, SI-067)

Status: decided 2026-12-17 (with an M5e coverage note)

Spec: `spec/borrow-checker.md` §10.4, Q192/Q207, SI-067;
`compiler/docs/sir.md` "Region inference" item 3.

Reading implemented: `drop_slots` computes a per-declaration profile (one
bit per lifetime parameter, `NONE`/`REC`/`FULL` per type parameter) by a
monotone fixed point over fields and variant payloads plus the `Drop`
satisfaction (`dk_rule2`): a `Drop` satisfaction makes every lifetime
argument live and every type argument live unless the satisfaction's
`may_dangle` bit (in the satisfaction's full generics list, SI-067) says
otherwise; `own`/`gc` recurse (treat the argument as `may_dangle`);
`Held(a, T)` has no data and no drop; leaf borrows (`ref`, `mut`, slices,
`str`, `ptr`, `fn`) use no lifetime; `dyn_own` is fully live, `dyn_ref`/
`dyn_mut` not. A drop-bearing declaration whose `Drop` satisfaction is not
in the table is read conservatively (all slots live).

Coverage in `test_chk_slots.c`: `Vec(ref(a, T))` with `may_dangle(T)`
accepted; non-`may_dangle` `Audit(ref(a, T))` live; a guard `Scratch(a)`
and a wrapping struct; leaf borrow rows; `own(Audit(ref(a, i32)))`;
`Held`; recursive `Rec(a)`/`RecPlain(a)`; conservative missing table;
`may_dangle` bit offset (bit 1 after a leading lifetime vs bit 0). Also
`test_chk_liveness.c::test_dropck_leaf_borrows` checks drop-live slots.

Gaps:

- The fixed point runs at most 64 passes without checking convergence. The
  lattice height bounds the number of passes needed by a dependency chain
  longer than 64 declarations; such a chain would under-approximate
  silently (conservative in the wrong direction). No test reaches the cap.
- The `may_dangle` test ignores bits >= 32 (`pj->idx < 32`); a satisfaction
  with more than 32 generics treats higher type parameters as not
  may-dangle.
- No test covers `gc(T)` on drop, a satisfaction with const arguments, or
  mutual recursion through two drop-bearing types; there are no `.sc`
  conformance fixtures for `drop_slots` yet (the e4x ownership suites use
  hand SIR/mock types).

## SI-084. M5c review notes: invariants, verified tests, and stage boundary (ISS-430)

Status: decided 2026-12-17

Spec: `spec/borrow-checker.md` §10.4-§10.6, §10.12; plan Design
"Region inference" items 1-9, D10; `compiler/docs/sir.md` "Region inference".

Invariants verified by reading and the unit suites:

- **No region data in SIR.** Regions live only in `RegionCx`; `SirTy` is an
  M3 type seen through `TyView`, and `tyview_real.c` wires `slots` and
  `drop_slots` to `ty_slots`/`drop_slots` (c30, checked by
  `test_chk_slots.c::tyview_real_wiring`). A type parameter has no slots
  (D10).
- **Variable layout.** Variable 0 is `static` and contains every element;
  variables `1..nuniv` are universal lifetime parameters seeded with every
  body point plus their closure's end markers; then one chunk per local
  (`local_nslots[l]` = `ty_slots` count) then one scope variable per
  `IN_SCOPE_ENTER` terminator in block order (`test_chk_region_core.c`
  covers allocation and `regions_scope_var`/count; `test_chk_regsolve.c`
  covers universal seeding/justification and E010).
- **Liveness.** `live_compute` runs backward use-live and drop-live over
  the numbered CFG; `regions_liveness` adds every use-live point to all
  slot regions, and for drop-live-only locals only the slots selected by
  `drop_slots` (`test_chk_liveness.c` covers loops, joins, projected
  destinations, `ST_FREE`/`ST_CONSUME`/`ST_STORAGE_*`, drop-live, leaf
  borrows; `test_chk_slots.c` covers masks).
- **Solver.** `regions_solve` deduplicates constraints in place keeping the
  first occurrence, computes the least fixed point of `longer |= shorter`
  with a worklist, and ignores out-of-range ids; returns 1 only when
  variables exist without a value table (`test_chk_regsolve.c`: fixed
  point, duplicate dedup, cycles, universal regions, chain explanation).
- **Elision and slots.** `sig_elide` is the only elision pass and reports
  E010; `sig_of` caches positives and negative entries per declaration id;
  `sig_instantiate` allocates a fresh contiguous block per call and expands
  `SG_TPARAM` through the caller's type arguments
  (`test_chk_elide.c`, `test_chk_region_core.c`,
  `test_chk_variance.c` for variance tables and `Held`/`dyn_own`/
  recursion/interior invariance).
- **Stubs boundary.** `regions_run` and `conflict_run` remain no-ops
  (`stub_regions.c`, `stub_conflict.c`) as the stage plan requires ("No
  pass changes yet"). Consequently M5c has **no conformance fixtures**: all
  region, elision and loan coverage is unit-level over hand-built SIR and
  the mock `TyView` (`test_chk_variance`, `test_chk_slots`,
  `test_chk_elide`, `test_chk_regsolve`, `test_chk_liveness`,
  `test_chk_loanscope`, `test_chk_sigcmp`, `test_chk_region_core`).

Commands run at review time (branch `safec-m5-c50`, base `118bea7`):

- `make -C compiler -j8 build` — pass.
- `make -C compiler hdrcheck` — pass.
- `make -C compiler test-unit -j8` — 168 passed, 0 failed (includes all
  eight M5c unit binaries plus M5a/M5b/M5d unit tests).
- `sh compiler/tests/run.sh sir` — 32 passed, 0 failed.
- `sh compiler/tests/run.sh ownership` — 44 passed, 0 failed.
- `sh compiler/tests/run.sh -j 8` (full baseline, repeated after the
  comment fixes) — 1253 passed, 39 failed, 0 skipped, 0 xfail; the 39
  failures are pre-existing M5a/M5d/M4 debt recorded in `m5a.md` SI-091,
  not M5c (no region pass is active). A first full run reported 1252/40
  because `native/ok_bounds` failed transiently; it passed in the rerun
  and in the isolated `native` area run.

Remaining M5c gaps (to be closed by e12/e13/e15/e21/e22/e33):

- `regions_run`/`conflict_run` are still stubs; no end-to-end `.sc`
  borrower diagnostics exist yet.
- No constraint generation consumes `sig_instantiate` / `CallInst` yet; no
  `IN_SCOPE_ENTER` scope-point fill; no loan-region constraint
  (`rl: dst_slot0`) is generated by a pass yet. The unit tests build
  `RegionCx` values directly.
- `loan_in_scope` has no active-bit query and uses O(body) lookups per
  call (SI-076, SI-078).
- `facts_loan_live` does not apply the region filter (SI-080).
- Requirement-op elision primary path untested (SI-082).
- `region_explain` is heuristic (SI-079); drop profile cap (SI-083).
- Closure child signatures carry no region slots (`build_closure.c`
  comment); M5c's slot code takes named declaration signatures.
- Stale comments fixed during review: `variance.c`/`tyslots.c`/`dropck.c`
  now name `check/slots.h` as the declaration header, `sigcache.[ch]`
  reference design item 4 (not the nonexistent item 17), `regvars.c` names
  the d12/e12 constraint pass, `check.h` states the three registered-pass
  phases and the actual `check_fn` order, and `build_expr.c`/`build_call.c`
  no longer claim the closure/goto/intrinsic accessors are unimplemented.

## SI-085. M5c header additions beyond the a03 scaffold (ISS-430)

Status: decided 2026-12-17

Spec: plan Interfaces "Headers owned by M5" (a03 scaffolds `check.h`,
`facts.h`, `region.h`, `sig.h`, `own.h`).

Reading implemented: the M5c tasks added private headers without editing
the a03 scaffold signatures: `check/slots.h` (variance/slots/drop_slots),
`check/sigcache.h` (`CallInst`, `sig_instantiate`), `check/regvars.h`
(`regions_new_vars`, `regions_slot_var`, `regions_scope_var`,
`regions_scope_count`), `check/univ.h`, `check/liveness.h` (`Live` API),
`check/intrin_rules.h` (d12) and `check/unsafe_setjmp.h` (d15). The public
entry points in `region.h`/`sig.h`/`check.h` match the plan's names and
signatures. `regions_new_vars` appends variables to the arena-owned
`RegionCx.val` table and keeps a process-global capacity side table keyed
by `(RegionCx *, val)`; this is single-threaded-compiler safe but is a
process-lifetime allocation, not per-body state.
