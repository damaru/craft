# M5b spec-issues fragment (ISS-406)

Findings and decisions of the M5b ownership/drop-elaboration stage
(`docs/plans/compiler-m5-sir-borrowck.md`, tasks b01-b18 and b30-b50).
`e60` merges this fragment into `docs/spec-issues.md`; entry numbers are
local to this fragment until that merge.

## SI-070. Defer-copy expression origins lacked the exit-edge kind (ISS-406; Q79)

Status: decided 2026-12-17

Spec: `spec/borrow-checker.md` §10.3 (Q79: a diagnostic inside a copied
`defer` body is reported once, at the `defer`, naming the exit edge);
`compiler/docs/sir.md` "Origins" (`SirOrigin.defer` copy id and `edge` exit
kind).

Reading implemented: the M5a builder stamped the exit-edge kind on the
exit-sequence statements of a copy (`ST_STORAGE_DEAD`, scope drops) but
ordinary expressions inside the copied `defer` body had `edge == 0`. The
b16 diagnostic workaround therefore said only "on the exit edge" for those
expressions. b50 propagates the edge kind into the copy through
`Bld.exit_edge` (`build_core.c`, `build_scope.c`), so every statement and
terminator in a copied `defer` body carries the exit-edge kind (including
nested defer copies on the same edge). `own_diag.c` again names the exact
edge (`return`, `try`, `break`, `continue`, `goto`, `fall`). Affected SIR
goldens `tests/sir/ok_defer_lifo.sir`, `ok_defer_nested.sir`,
`ok_defer_err.sir` and the `.drops` goldens `ok_defer_lifo_drops.drops`,
`ok_defer_err_drops.drops` were refreshed; the changes are only the added
`/eN` suffix.

## SI-071. Guard read-only rule enforcement point (ISS-406; Q124, SI-066)

Status: decided 2026-12-17 (with an open M3/TyView cleanup)

Spec: `spec/borrow-checker.md` §10.2 (Q124): a guard sees each by-value
binding only as a shared borrow of the corresponding scrutinee part; a guard
may not move, `free` or `drop` any binding or the scrutinee (**E002**) and
may not form `^` on them (**E001**).

Reading implemented: M3 types a pattern binding once, by value, for the arm
and the guard, and `TyView` has no borrow-type constructor, so the M5a
`build_pat.c` `BA_SHARED` fallback cannot give the guard binding a
`ref(_, T)` local type; the guard view is an `RV_REF SB_SHARED` with loan
flavor `LV_GUARD` stored into the by-value local. The ownership dataflow
therefore saw a normal move of that local and did not reject `eat(v)` in a
guard. b50 enforces the Q124 rule in `src/sir/build_match.c`: after lowering
a guard (and before the arm body is lowered), the guard blocks are scanned
for moves, `free`, `drop`, `consume` and exclusive borrows (`SB_MUT` /
`SB_MUT_2PHASE`) of the guard binding locals or the scrutinee root, emitting
**E002** for move/free/drop/consume and **E001** for `^`. The fixtures
`tests/ownership/err_guard_move_binding.sc` and
`err_guard_excl_scrutinee.sc` assert the exact codes and lines;
`ok_match_guard.sc` covers the accepted guard shapes (including the
short-circuit guard fixed in SI-072).

Open: `^v` on an immutable pattern binding is rejected by M3 as **E003**
("cannot exclusively borrow an immutable place") before SIR, whereas Q124
names **E001**; `^o` on a mutable scrutinee reaches SIR and is E001. A
complete fix would let M3 type a guard binding as `ref(_, T)` (and add a
borrow-type constructor to `TyView`), after which the ordinary borrow rules
would handle both E002 and E001 without a builder-side scan. Until then the
builder check is the single enforcement point.

## SI-072. Short-circuit expression right operand temporaries at the join (ISS-406; Q140)

Status: decided 2026-12-17

Spec: `spec/language.md` §7.5 (Q140: temporaries have a statement/condition
scope and are dropped before the branch/join); `compiler/docs/sir.md`
"Points and numbering"/"Terminators"; `sir_verify` storage-state invariant.

Reading implemented: `build_agg.c`'s `agg_logic_into` lowered the right
operand of `a && b` / `a || b` in a branch block but left temporaries it
created in the enclosing scope. A comparison temp was therefore
`StorageLive` only on the right-operand edge and `StorageDead` only after
the join, so `sir_verify` rejected the body (`inconsistent storage state at
block entry`, `storage-dead of local ... that is not live`). This was the
root cause of the E399 builder-verification failures for short-circuit
conditions in guards (e.g. `Option.Some(v) if c && v.x > 0` and the same in
struct-pattern guards). b50 pushes a `BS_COND_TEMP` scope around the right
operand and pops it before the `GOTO` to the join, so its temporaries are
live and dead on that branch only. No golden changed; `ok_match_guard.sc`
now exercises this shape and builds/verifies.

## SI-073. E012 cannot be reached from a `.sc` fixture (ISS-406; §10.3)

Status: open (M3/M5 boundary)

Spec: `spec/borrow-checker.md` §10.3: `free` of a non-`own` value is
**E012**; `spec/language.md` §13.1 gives `free(p)` the parameter type
`own(T)`.

Reading implemented: M3's builtin typing of `free` rejects a non-`own`
argument with **E300** ("builtin 'free' expects an own(T) pointer") before
the borrow pass runs, so a conformance fixture cannot observe E012 through
`safec --check`. E012 is covered by the ownership unit tests
(`test_moves_impl.c`, `test_chk_moves.c`, hand SIR with `ST_FREE`/`IN_FREE`
on a `gc` or non-own local). Conformance fixtures cover the reachable
`free`/`drop` cases: move-after-free, double free, drop-after-move, and the
Q124 guard cases.

Open: either M3 should accept a wider `free` parameter type and let the
borrow checker classify E012, or the spec should say E012 is reachable only
through generic/FFI or hand SIR. This is an M3/M5 boundary decision, not a
change made by M5b.

## SI-074. M3 pattern checker rejects by-value binding of `own` fields (ISS-406; Q124, SI-066)

Status: open (M3 gap)

Spec: `spec/borrow-checker.md` §10.2 (Q124/SI-066): a by-value struct
destructure or `match s` moves non-`Copy` payloads, including `own` fields,
into fresh bindings; only a type satisfying `Drop` may not be destructured.

Reading implemented: M3's `pat_check.c` rejects a pattern binder whose
scrutinee part has type `own(T)` with **E300** "cannot match an owned value;
match &x or ^x". Consequently the b39 SI-066 conformance fixtures use
`pragma(no_copy)` struct fields (which are move-only but not `TY_OWN`) for
the accepted whole-struct destructure and for the Drop-type E002; a struct
whose fields are directly `own(T)` cannot be destructured by value through
`.sc`. The builder and ownership pass do implement the SI-066 part moves
(`SOF_DESTRUCT`, `ST_CONSUME`, `DROP_UNBOUND`) and are exercised by the
`pragma(no_copy)` fixtures and hand SIR unit tests.

Open: M3 should permit a by-value binder for an `own(T)` part in a
by-value struct/variant destructure or `match` (and still reject binding a
`Drop` type by value with E002 in the borrow pass), so SI-066's `own`-field
case can be tested end to end.

## SI-075. M5b review notes: invariants, codes, and pre-existing failures (ISS-406)

Status: decided 2026-12-17

Spec: `spec/borrow-checker.md` §10.1-§10.7, §10.12; plan "Handoff to M6"
(I1-I7).

Reading implemented and verified:

- Ownership lattice and joins: `own_join` 4x4 table and move-site
  provenance are covered by `tests/unit/test_chk_own.c`; move transfer,
  loop fixed point, reassignment, E002/E012 cases by
  `tests/unit/test_chk_moves.c`; drop elaboration, deletion, critical-edge
  splitting, implicit entry edges, renumbering and post-elaboration
  `sir_verify` by `tests/unit/test_chk_elab.c`.
- Q82/Q137 elaboration and `--explain-drops`: ownership fixtures under
  `tests/ownership/` (44 tests, 17 `.drops` goldens) pass; inserted drops appear as `DROP_INSERTED`, `implicit_drop`
  notes are emitted, and `explain_drops` prints the documented format.
- Invariants after `check_fn`: **I1** every surviving `ST_DROP` is of an
  `Owned` local (unreachable blocks are vacuous); **I5** trap/diverging
  calls have no successors and no drop points; **I7** elaboration calls
  `sir_number` and `sir_verify`; the targeted suites (`ownership`, `flow`,
  `match`, `exhaust`, `sir`) pass 140/140.
- `make -C compiler hdrcheck`, `make -C compiler test-unit -j8` and the
  targeted conformance run pass.

Pre-existing, unrelated full-conformance failures recorded (not addressed
by M5b; mostly M5a builder verification E399 and M4 generic-body debt):
`aggregates/ok_array`, `builtins/ok_from_int`,
`demand/ok_array_len_type`, `demand/ok_const_init_out_of_order`,
`demand/ok_expr_width_reentrant`, `generics/ok_add_constraint`,
`generics/ok_for_iterator_next`, `generics/ok_generic_construct`,
`generics/ok_index_constraint_has`, `generics/ok_index_generic_types`,
`generics/ok_inst_no_typeof`, `generics/ok_iterator_next`,
`generics/ok_methods_generic_type`, `generics/ok_out_two_improve`,
`generics/ok_qualified_op`, `generics/ok_qualified_op_user_requirement`,
`generics/ok_sat_method_lifetime`, `generics/ok_smoke_generic_fn`,
`generics/ok_unqualified_req_op`, `goldens/ok_aggregates_ok_array`,
`meta/g_meta_strings`, `meta/ok_g_fields_of`, `meta/ok_g_include_via_I`,
`meta/ok_g_include_via_rel`, `meta/ok_g_params_of`,
`meta/ok_g_variants_of`, `methods/ok_str_result`,
`quote/g_foreach_hand`, `quote/g_foreach`, `scripts/ok_map_check`,
`stdlib/ok_std_user_error`, `typeof/ok_local_const_array_len`,
`types/ok_rec_adt_indirect`. Full suite: 1259 passed, 33 failed.
