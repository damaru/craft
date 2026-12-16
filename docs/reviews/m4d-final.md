# Review D17: M4d gate, stubs, `map.sc`, remaining conformance, docs

Reviewed in worktree `safec-m4d` (branch `m4d`, base `a98fad1` = M4b + M4c +
M4p merged), after the D01–D16 commits:

- `compiler/prelude/{cmp,index,reqs}.sc` — the generic satisfactions and the
  forwarding `Iterator` unblocked (they were still the M4p commented-out text
  after M2g landed);
- `compiler/src/sema/gen_driver.c` (table `SatHost` installed in
  `gen_prepare_unit`), `dispatch.c` (`bare_unknown` on the first argument,
  `RES_STUCK`/`NONE` split, name-keyed `env_holds`), `sat_host.c` (`out_args`
  is the matched satisfaction's substituted tuple), `sugar_for.c` (a hole
  inside a constructor is E505), `index.c` (`key_integer`: an abstract key
  with `Integer(K)`), `gen_hooks.c` (`req_op_call`), `call.c` (`req_op`
  hook), `typer.h` (`TcGenHooks.req_op`), `tc.c` (default hook),
  `sci_write.c`/`exports.c`/`collect_req.c` (an operation's own `where` and
  generics, and an unwritten result as `void`, in the interface record);
- `compiler/src/sema/gen_stage.c` (D02: `prelude_reqs_bound`, E399 naming the
  missing `PreludeReq`), `tests/prelude/ok_load.sc`;
- `tests/generics/map_stubs/std/{vec,hash}.sc` (D03/D04),
  `tests/generics/err_map_missing_eq.sc` (D06), `tests/generics/ok_inst_dump.sc`
  + regenerated `.insts` (D14);
- `tests/prelude/` D07–D10 fixtures (30 new files), `tests/dynobj/` D11/D12
  type-level fixtures (4);
- `docs/generics-impl.md` (D15), `compiler/docs/spec-issues.md` SI-051..SI-064
  (D16), `compiler/tests/qrows.d/m4.txt` (D16).

Authorities: `spec/generics.md` §1–§5, `spec/rules.md` B.3/B.5/B.9/G.4.0/
H.1–H.8, `spec/language.md` Q135/Q154/Q156/Q175/Q185, `spec/lib/vec.md` §4,
`spec/lib/hash.md` §Requirements, `spec/examples/map.sc`; the plan's
Requirements 1–37.  Statements marked **read** are code reading; **probe** were
run against `compiler/build/safec` (ASan/UBSan).

## Gates at review time

| gate | result |
|---|---|
| `make -C compiler` | exit 0 |
| `make -C compiler hdrcheck` | exit 0 |
| `make -C compiler test` | all targets passed |
| — `test-unit` | **148 passed, 0 failed** |
| — conformance | **1183 passed, 0 failed, 0 skipped, 0 xfail** (baseline 1148) |
| — cli | **93 passed, 0 failed** |
| — build | **18 passed, 0 failed, 0 skipped** |
| `make -C compiler qcheck STRICT=1 DUE=M4` | exit 0 (no row due at or before M4 without a test) |
| `sh compiler/tests/run.sh stdlib` | 9 passed, 0 failed |
| `sh compiler/tests/run.sh prelude` | 31 passed, 0 failed |
| `sh compiler/tests/run.sh dynobj` | 4 passed, 0 failed |
| `sh compiler/tests/run.sh generics` | 105 passed, 0 failed |
| `sh compiler/tests/run.sh coherence` | 31 passed, 0 failed |

New conformance fixtures: prelude +29, dynobj +4, generics +1 (`err_map_missing_eq`),
prelude +1 (`ok_load`) = +35.  No new skips; the two M4c skips that had been
unskipped stay passing.  `ext-tests/` untouched.

## Requirements verdicts

| Requirement | Verdict |
|---|---|
| 32 conformance suites, `// q:` headers, qrows budget | **Conforms**: `tests/generics`, `tests/coherence`, `tests/dynobj`, `tests/prelude`; `qcheck STRICT=1 DUE=M4` exit 0; Q71 due M6, Q126 due M3, Q147 due M2, Q178 due M7 as the plan states |
| 33 `spec/examples/map.sc` type-checks against the stubs | **NOT MET — MD-1 (high)** |
| 28 prelude real SafeC; every requirement bound | **Conforms** (D02 assertion; `ok_load.sc`); the prelude's generic satisfactions were blocked at base and are now active (**MD-3**) |
| 20/22 host answers, improvement | **Conforms**; host contract refined (**MD-6**) |
| 24 trait-object formation / object safety | **Conforms** at type formation (`dynobj` fixtures, probes) |
| 25/26 coercion, call modes, reborrow, vtable in the checker | **Not wired — MD-2 (high)**; the type-level library exists (M4c) |
| 9/10/11/12/16/19 dispatch, E506/E507/E508/E505, calls, aliases | **Conforms** (existing `generics`/`coherence` + new prelude fixtures) |
| 29 `Integer`/`Ord`/`PartialEq` prelude policy | **Conforms**; `T.checked_from` untested (**MD-4**) |
| 34/35/36/37 `Held`, `typeof`, enum discriminants, strict instances | **Conforms / documented** (D15 states Q203) |

## Findings

**MD-1 (high) — Requirement 33 is not met: `spec/examples/map.sc` does not
type-check against the D03/D04 stubs; D05 and D13 are not added.**
*Probe* (`safec --check -I compiler/tests/generics/map_stubs spec/examples/map.sc`)
still reports errors.  Three independent gaps, none of them in the stubs:
1. `Vec(usize).new()` / `Map(K, V).new()`: M2/M3 have no path for a
   type-application receiver (`Type(args).method`).  The parser reads
   `Vec(usize)` as a call of the type head; `check_method_call` only handles a
   bare type name receiver.  `const has = Map(K, V).has;` (a method referenced
   as a bound-function value through a type application) is the same gap.
2. Included units (`include(std/vec.sc)`, `include(std/hash.sc)`) come back
   from `exports_from_sci` as fresh stub declarations, while M4's
   requirement/satisfaction tables are keyed by the *source* unit declarations
   (RS-1 `req_by_decl` identity).  `Hash.hash` now resolves through
   `gen_collect_req` on the stub, but `Vec`'s `Index` satisfactions (declared in
   `std/vec.sc` against the source `Vec` decl) never match a query whose first
   argument is the importing unit's stub `Vec`.  This is ISS-702 item 5 in its
   general form: `@sats` is empty for source units and `iface_sats.c` could not
   rebuild ADT arguments anyway.
3. `map.sc`'s `Hash.hash(SipHash13, &k, ^h)` needed a new checker path
   (`req_op`); that part is implemented and probed on a self-contained unit
   (`t9.sc` in the session: explicit type argument, operation `where`, void
   result across the interface) — D05's blocker is 1 and 2.
`tests/generics/map_check.sh` and `tests/generics/ok_alias_hashmap.sc` (D05,
D13) were therefore not written rather than written failing or skipped.  D06
was kept self-contained (a local requirement) so the E505 diagnostic is tested
now.  Next steps: canonicalise interface stub declarations to the source
declarations M4 collects (or collect satisfactions for the stub view and carry
`@sats` with ADT args), then add the type-application receiver path.

**MD-2 (high) — trait-object coercion, calls and reborrow are not wired into
M3's checker (D11/D12 remainder).**  `ty_ctor_dyn` and the M4c library exist,
and `dynobj` now tests formation (E505 not object safe, own-parameter
operation, multi-parameter requirement, the three constructors, bounds, a
written payload).  `&x` → `dyn_ref`, `^x` → `dyn_mut`, `own(x)` → `dyn_own`,
`d.m()`, `R.op(d)`, `&d`/`^d`, and the E300 (ref → dyn_mut) / E003
(dyn_ref calling `self: mut`) diagnostics are absent: `coerce.c`, `method.c`
and `call.c` have no `TY_DYN` branch and nothing calls `dyn_coerce`,
`dyn_can_call` or `dyn_reborrow_type`.  Recorded as SI-064.

**MD-3 (medium) — M4d changed shared layers and two legacy fixtures; reviewed
and accepted.**  (a) The M4p prelude kept the generic `PartialEq`/`PartialOrd`/
`Index*`/`IntoIter`/`Iterator` satisfaction rows commented out for want of M2g;
without them D07–D10 cannot pass.  Unblocking is spec-driven (`spec/generics.md`
§4, §7.1, Q139).  (b) `gen_prepare_unit` now installs the table-backed `SatHost`
before typeck; this exposed five fixtures that relied on M3's simple host:
`index/ok_user_indexmut`, `ok_user_indexset`, `ok_index_compound_key`,
`err_user_index_compound_bool` and `flow/err_for_hole_not_iter`.  They were
fixed by matching the spec (`dispatch.c` lets a matched satisfaction fill a
variable in a later argument and returns its tuple, `sugar_for.c` reports E505
for a hole inside a constructor) — no fixture expectation was weakened.
(c) `coherence/ok_orphan_head_array` now uses a user requirement `Mark([2]Point)`:
`PartialEq([2]Point)` genuinely overlaps the prelude's generic `PartialEq([n]T)`
(E506, H.2) once the latter is active.  `generics/ok_reqs_dump.reqs` was
regenerated (35 added lines, all the unblocked prelude satisfactions).

**MD-4 (medium) — D09's `T.checked_from(I, x)` is untested.**  The prelude's
integer method table (`ints.sc` Q179 entries, including `checked_from`) is
still `BLOCKED(M2-methods)`: a method name can be declared for one type only
today, so the twelve `T.checked_from` declarations collide (E201).  D09 covers
`Integer(T)` for `i32`/`c_int`/`usize` and E505 for `bool`/`f64`/enum plus the
E506 user-satisfaction check; `checked_from` waits on the M2 method-name fix
and the table unblocking.

**MD-5 (low) — the interface change for requirement operations is not unit
tested.**  `sci_write.c:req_op_rec` now writes an operation's `where`, and
`exports.c`/`collect_req.c` read it and keep an unwritten result as `void`;
probed end to end through `include(std/hash.sc)` but no `tests/unit` test
round-trips it directly.  Also `collect_imported` rebuilds an operation's own
generics from `as.fn.params` (where `hir_fn` keeps parameter-list generics, not
`as.fn.gen`), which is fragile if M2 ever normalises that.

**MD-6 (low) — dispatch semantics refined (Requirements 20/22).**  Only a bare
unsolved variable in the *first* argument is `RES_STUCK`; a variable in a later
argument is filled from the matched satisfaction and `out_args` is the matched
satisfaction's substituted tuple (the `typer.h` `out_args` contract says "may
bind variables", and M3's index desugar relies on it).  `RES_NONE` is returned
when no candidate matches a type whose head is concrete.  Consistent with
H.4/A20; the change is documented in `dispatch.c`.

## M4c carry status (ISS-701)

| Carry | Status |
|---|---|
| MC-1 `own(T)` → `dyn_own(R)` obligation | Open (M5) |
| MC-2 obligation under the NULL declaration | Open (M5) |
| MC-3 written payload vs source payload in `dyn_coerce` | Open; with MD-2 nothing in the checker calls `dyn_coerce` yet |
| MC-4 builtin/assumed satisfaction vtable | Open (SI-049) |
| MC-5 object-safety E505 message detail | Open (low) |
| MC-6 receiver index 0, vacuously safe imports | Open (low) |
| MC-7 bound list on all three constructors | Decision recorded SI-048 |
| MC-8 `check_wf` does not re-walk a `TY_DYN` payload | Accepted; the payload is checked by the constructor's `wf_note` (as `err_e505_wf_dyn_payload_wf` shows) |

## Test coverage gaps

- Requirement 33's `map.sc` check (MD-1) and the D13 alias test.
- Trait-object coercion/calls/reborrow (MD-2).
- `checked_from` (MD-4).
- `prelude/laws.sc` still lines only the laws the curried-implication grammar
  can spell (`reflexive`, `irreflexive`, `le_total`, `lt_equals`); `Eq`/`Ord`
  satisfactions for slices, arrays, tuples, `Option`, `Result` remain commented
  in `laws.sc` as generated from `tools/laws.tab`, so `where Eq([]T)`-style
  constraints are not satisfiable yet.  M7's law work owns that table.
