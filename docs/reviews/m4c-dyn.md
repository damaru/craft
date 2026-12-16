# Review C13: M4c trait objects (`dynobj_*`, `ty_ctor_dyn`)

Reviewed in worktree `safec-m4c` (branch `m4c`, base `f45fe87`), after C01–C12:

- `compiler/src/sema/dynobj.h` (25 lines) — the scaffold exactly as given in the
  plan's Interfaces;
- `dynobj_safe.c` (173, C02), `dynobj_call.c` (22, C03), `dynobj_bounds.c` (50,
  C04), `dynobj_vtable.c` (72, C05), `dynobj_coerce.c` (212, C06),
  `dynobj_reborrow.c` (33, C07), `dynobj_ctor.c` (289, C08);
- the wiring these needed beyond the named files (recorded as deltas below):
  `prelude.c:78-84` (the three names registered as contextual `DK_CTOR`),
  `hir_build_ty.c:157-171` (`NK_DYN_BOUND` kept as an `HT_TUPLE` of bound paths
  instead of arriving as `HT_ERR`), `gen_hooks.c:59,618` (`ctor_dyn` is
  `ty_ctor_dyn`), `check_wf.c:406-411` (`walk_type` does not re-walk a `TY_DYN`
  payload), `generics.h:110-113` (`GenCtx.dynob`, the opaque obligation table);
- what they call: `req_resolve`/`req_holds`/`req_builtin` (`dispatch.c`,
  `req_builtin.c`), `req_known`/`req_prelude_of`/`req_by_decl`/`sattab` (M4a),
  `gen_collect_req` (`collect_req.c`), `ty_dyn` (`types.c:383`), `wf_note`
  (`check_wf.c:667`), `gen_env` (`env.c`), `ty_needs_drop` (`traits.c`).

Authorities, in this order: `spec/generics.md` §5 (object safety, receiver
table, lifetimes, reborrow, coercion, thread bounds), `spec/language.md` Q135
and Q154, `spec/rules.md` H.6, `spec/borrow-checker.md` §10.6 (variance).
The plan's Requirement 24 and Requirement 25 are treated as a claim to be
checked; where plan and spec differ, the spec wins.

Scope note: this is the type-level library of M4c (unit tests only). There is
no M4c conformance area: `tests/dynobj/` fixtures are M4d (D11/D12), and
`dyn_coerce`/`dyn_can_call` have no caller in the compiler yet. Statements
marked **read** are code reading; statements marked **probe** were run against
`compiler/build/safec` (ASan/UBSan) on a throwaway `/tmp/*.sc`, or through the
new unit tests.

Gates at review time, run in this worktree:

| gate | result |
|---|---|
| `make -C compiler` | exit 0 |
| `make -C compiler test-unit` | **148 passed, 0 failed** (142 baseline + 6 new) |
| `make -C compiler test` — conformance | **1148 passed, 0 failed, 0 skipped, 0 xfail** |
| — cli | **93 passed, 0 failed** |
| — build | **18 passed, 0 failed, 0 skipped** |
| `make -C compiler hdrcheck` | exit 0 |
| `make -C compiler qcheck` | exit 0 |
| `sh compiler/tests/run.sh stdlib` | 9 passed, 0 failed |

Counts: **3 medium, 5 low**, plus the plan deltas and the fixture edits.

---

## What was checked against which requirement

| Requirement | Where claimed implemented | Verdict |
|---|---|---|
| §5 object safety (receiver-only `T`; no own type/const params or constraints; lifetime params allowed; single-type-parameter requirement; E505) | `dynobj_safe.c:71-171`, `dynobj_ctor.c:225-244` | Conforms on every shape the unit tests and probes reach; receiver index assumed 0 (defensible under language §6.7, **MC-6**); requirement-level `const` parameter reported as `OBJ_OWN_PARAMS` with an operation-worded message (**MC-5**) |
| §5 receiver table (`dyn_ref`: ref; `dyn_mut`: ref+mut; `dyn_own`: ref, mut when `var`, own consuming; forming allowed even when some op uncallable; E003) | `dynobj_call.c:11-21`, `dynobj_safe.c:171-173` | Conforms exactly; `dyn_coerce` never refuses an object because an operation is uncallable (conforming: forming is allowed) |
| §5 lifetimes (`dyn_ref`/`dyn_mut` payload behind borrow; `dyn_own(R)` static payload; `dyn_own(R + a)` payload outlives `a`, object may not outlive `a`; covariance; `R + Send + Sync + a`) | `dynobj_bounds.c:35-49`, `dynobj_ctor.c:193-264`, `dynobj_coerce.c:157-210` | Conforms as type/bounds data; **MC-1** (no obligation recorded for `dyn_own(R)`) and **MC-2** (obligation key depends on `curenv`) |
| §5 reborrow (`&d` → `dyn_ref(b)`, `^d` → `dyn_mut(b)`, `^` on `dyn_ref` E003 at caller) | `dynobj_reborrow.c:16-33` | Conforms; NULL for `^` on `dyn_ref`, bits and type args carried |
| §5 coercion (`&x`→`dyn_ref`, `^x`→`dyn_mut`, `own(T)`→`dyn_own`, `as` or boundary, shared never `dyn_mut`, `own` lifetime rule, thread bounds) | `dynobj_coerce.c:133-212` | Outcomes conform to the enum and the §5 sentences; **MC-3** (written payload ignored), **MC-4** (builtin/assumed satisfaction → no vtable) |
| §5 thread bounds through `GenHooks.send_sync` | `dynobj_coerce.c:111-123` (`req_holds` → `req_builtin` → `g->hooks.send_sync`) | Conforms: the hook is asked about the **source** type with `PR_SEND`/`PR_SYNC`; `unsafe satisfy Send/Sync` is seen through the same `req_holds` path |
| §5 object safety in the type constructor (`dyn_ref`/`dyn_mut`/`dyn_own` from `HirTy`, E505, payload wf) | `dynobj_ctor.c:173-289` | Conforms; E300 for malformed applications, E505 for non-requirement / non-object-safe; wf note queued `WF_DYN` and drained |
| Requirement 24 (plan) | as above | Conforms except the findings above |
| Requirement 25 (plan) | `dynobj_coerce.c`, `gen_dyn_obligations` at 94-109 | Partial: **MC-1**, **MC-2**, **MC-3** |
| Q135 (sized trait object, no unsized `dyn`, no `own(dyn R)`) | `types.h` `TY_DYN` (fixed-size pair), `ty_dyn` | Nothing in M4c creates an unsized type; `dyn_own(dyn_ref(...))`? — see "Checked and found conforming" |
| Q154 (no RTTI, vtable carries no type identity, lifetime exemption, payload lifetimes) | `dynobj_vtable.c:31-72`, `dynobj_safe.c:116-128` | The `Vtable` is M4's compile-time record (`req`, `payload`, `sat`, entries, `has_drop`); it carries no discriminant or type test; emitted layout is M6s |
| rules.md H.6 (no run-time dispatch except trait objects) | the three `dyn_*` types; `dyn_vtable` | Conforms at type level: dispatch is named in the type of the value (`dyn_ref`/`dyn_mut`/`dyn_own`) |

---

## Findings

### MC-1 (medium) `own(T)` → `dyn_own(R)` records no `DynOutlives` obligation, so M5 has no site for the "payload lifetimes are `static`" rule

**Rule.** generics.md §5, *Lifetimes*: "A `dyn_own(R)` payload must hold no
borrow: `own(T)` coerces to `dyn_own(R)` only when every lifetime in `T` is
`static`."  Plan Requirement 25: M4 "checks no region itself" and records the
coercion in `gen_dyn_obligations` for M5.

**Code.** `dynobj_ctor.c:218-219` gives `dyn_own(R)` (no lifetime bound) the
`static` region (`obj_life = region_static(...)`).  `dynobj_coerce.c:160-162`
takes the obligation's bound only for `m == DYN_OWN && dyn_ty->rg->k ==
RG_NAMED`:

```c
if (m == DYN_OWN && dyn_ty->rg && dyn_ty->rg->k == RG_NAMED)
    outlives = dyn_ty->rg;
```

and `dynobj_coerce.c:202-210` records an obligation only `if (outlives)`.
Thus an `own(T)` → `dyn_own(R)` coercion returns `DCO_OK` with
`out->bounds.outlives == NULL` and adds nothing to `gen_dyn_obligations`.
`test_dyn_coerce.c` pins this behaviour today ("`dyn_own(R)` without a lifetime
bound records nothing", `outlives_obligation`).

**Verified probe (unit).** `test_dyn_coerce` `outlives_obligation`: after two
`dyn_own(R + a)` coercions `gen_dyn_obligations` returns 2, and the following
`dyn_own(R)` coercion (region `static`) returns `DCO_OK` while the count stays
2 and `out.bounds.outlives` is NULL.

**Effect.** M5's region solver (its tasks e10–e12) can only learn about
coercions through `gen_dyn_obligations`; without an entry with `bound =
static` it cannot report a borrowed payload coerced into `dyn_own(R)`.  Not
fixed here (review is documentation only).  The likely fix is to record the
obligation for `dyn_own` whenever `rg` is `static` as well, carrying the
static region in `DynOutlives.bound`; see also SI-049.

### MC-2 (medium) the obligation is attributed to `g->curenv`'s owner only; outside a generic body it lands under the NULL declaration

**Rule.** generics.h:87-88 and 127: `DynOutlives` is recorded "per definition"
and read by M5 as `gen_dyn_obligations(g, fn, &out)` for the enclosing
definition `fn`.

**Code.** `dynobj_coerce.c:125-131`:

```c
static Decl enclosing_decl(GenCtx *g) {
    if (!g) return NULL;
    if (g->curenv)
        return g->curenv->gen ? g->curenv->gen->owner : NULL;
    return NULL;
}
```

and `dynobj_coerce.c:209` calls `oblig_add(g, enclosing_decl(g), &ob)`.
`g->curenv` is set by `gen_set_env` around a generic body
(`check_body.c`/`gen_body_env`); during M3's non-generic body typing, or while
a signature is elaborated before an `Env` is installed, `curenv` is NULL and
the obligation is stored in the list keyed `NULL`, which no
`gen_dyn_obligations(g, fn, ...)` for the real `fn` will return.  The
signature chosen by the plan (`dyn_coerce(g, env, src, dyn_ty, out, expr, at)`)
has no `fn` argument, so the caller cannot pass it.

**Verified probe (unit).** `test_dyn_coerce.c` `outlives_obligation` can only
observe the obligation because it first builds `env_owned` (a `Generics` whose
`owner` is `w.fn`) and calls `gen_set_env`; removing that call records under
`NULL` and `gen_dyn_obligations(g, w.fn, &obs)` returns 0.

**Effect.** M4d wiring a non-generic body, or any signature site, would lose
its obligations.  The fix is to resolve the enclosing declaration from the
`Tc` currently being typed (`g->tcx->fn`, as `ty_elab` does) when `curenv` is
NULL, or to pass the enclosing `Decl` through; recorded for M4d/M5.

### MC-3 (medium) a written payload argument `R(P)` is stored in `TY_DYN` but ignored by `dyn_coerce`

**Rule.** SI-048 records that M4c accepts the written payload form
`dyn_ref(a, R(P))` and stores `P` in `TY_DYN`'s type arguments (evidence:
`dynobj_ctor.c:265-284`, printed `Req(i32)` per `typrint.c:107-130` and
`test_ty_print.c:163-173`).  generics.md §5 does not define a mismatch case
for a written payload.

**Code.** `dynobj_coerce.c:133-212` never reads `dyn_ty->kids` or `dyn_ty->n`;
the payload is always `src->elem` (`dynobj_coerce.c:185`), and `DCO_OK` is
returned whenever `R(src->elem)` resolves.  So `&x` with `x: Point` coerces to
`dyn_ref(a, Talk(Cell(i32)))` even though the object names `Cell(i32)`.
`dynobj_reborrow.c:30-31` then copies `dyn_ty->kids` onto the reborrow, so
the wrong written payload survives.

**Verified probe (read; no compiler caller yet).** Read of the two functions;
no conformance fixture exercises a written payload besides
`err_e505_wf_dyn_payload_wf.sc`, which never reaches coercion.  A unit probe
in `test_dyn_coerce` would need a `dyn_ty` built with `kids`; the code path
takes `src->elem` regardless.

**Effect.** If M4d's checker uses the written payload (SI-048), a mismatch is
accepted.  Recorded as SI-050 with the recommended outcome `DCO_MODE` when
`dyn_ty->n == 1` and `dyn_ty->kids[0]->shape != src->elem->shape`.  Not fixed
here (review is documentation only).

### MC-4 (low) `dyn_vtable` returns NULL for `RES_BUILTIN` and `RES_ASSUMED`, so a marker-requirement or assumed trait object can never be coerced

**Rule.** generics.md §5 says a requirement `R(T)` may be used in a trait
object if it is object safe; it does not restrict `R` to requirements with
user satisfactions.  §5 *Coercion* says "`T` satisfies `R`".

**Code.** `dynobj_vtable.c:46-48` accepts only `res.kind == RES_FOUND &&
res.sat`; everything else returns NULL, and `dynobj_coerce.c:187-189` turns
that into `DCO_NO_SAT`.  `dyn_object_safe` has no check for a requirement with
no operations or a compiler-satisfied one.

**Verified probe.** `/tmp/dyncopy.sc`: `requirement`-free
`fn f(a: lifetime, d: dyn_ref(a, Copy)) -> i32` is accepted with rc 0 (the
`Copy` requirement has one type parameter and no operations, so
`dyn_object_safe` is trivially true).  The unit test
`test_dyn_vtable.c` `entries_and_drop` shows the NULL-for-no-record path.
Recorded as SI-049.

### MC-5 (low) the object-safety E505 message loses the operation index for `OBJ_OWN_PARAMS`, and uses operation wording for a requirement-level const parameter

**Rule.** Nothing normative on wording; E505 is the right code (§5).

**Code.** `dynobj_safe.c:97-108` returns `OBJ_OWN_PARAMS` both for a
requirement-level `const` parameter and for an operation's own type/const
parameter (`bad_op` is set in the loop at 116-136).  `dynobj_ctor.c:236-243`
takes the short message when `why == OBJ_MULTI_PARAM_REQ || why ==
OBJ_OWN_PARAMS`: "requirement `R` is not object safe: an operation has its
own type or const parameters" — naming no operation even when `bad_op` says
which one, and blaming "an operation" for a requirement-level parameter.

**Verified probe.** `/tmp/dynownp.sc` gives `operation`-less text:
`requirement M is not object safe: an operation has its own type or const
parameters`; the two-parameter probe `/tmp/dynbad2.sc` gives the distinct
`it must have exactly one type parameter`.

### MC-6 (low) receiver index assumed 0; an imported requirement with no collected operations passes vacuously

**Rule.** §5: "`T` appears only as the receiver (`self: ref(T)` ...)".  The
language requires a method's receiver to be the explicit first parameter
(`spec/language.md:675`), so position 0 is right for any well-formed
declaration.

**Code.** `dynobj_safe.c:140-164` tests `sig->kids[0]` against
`receiver_ok` and forbids `T` in `sig->kids[1..]` and in `sig->elem`.  An
operation with `sig == NULL` (an imported requirement whose `.sci` carried no
signature) is reported `OBJ_T_NOT_RECEIVER` (false negative); an imported
requirement whose record has `nops == 0` (M4b **SW-1**, `collect_req.c:109`
`collect_imported` builds no ops from an empty `as.req.ops`) passes
`dyn_object_safe` vacuously (false positive).  Both are inherited from SW-1;
no new bug beyond it, recorded as a carry.

### MC-7 (low) bound lists accepted on all three constructors, not only `dyn_own` (decision recorded)

**Rule.** generics.md §5 shows the bound list only on `dyn_own`
(`dyn_own(R + Send + Sync + a)`), while the thread-bound paragraph says "a
trait object is `Send` or `Sync` only when the bound is written in its type,
as `R + Send`".  `types.h:45` defines `DB_SEND`/`DB_SYNC` for any `TY_DYN`.

**Code.** `dynobj_ctor.c:199-214` passes the whole second argument of
`dyn_ref`/`dyn_mut` through `parse_spec(..., allow_list = true)`; a list sets
the bits and the lifetime.  `/tmp/dynbad5.sc` (`dyn_ref(a, Shape + Send)`) is
accepted, rc 0.  Accepted by choice (recorded in SI-048); no code change
needed unless the spec narrows it.

### MC-8 (low) `check_wf.c` no longer walks a `TY_DYN` payload; only the constructor's `wf_note` checks it

**Rule.** Requirement 15 / Q156: a written type is well formed at every
written type expression; §5 SI-048 for the payload argument.

**Code.** `check_wf.c:406-411` breaks on `TY_DYN` without walking `kids`,
with the comment that `dynobj_ctor.c:285` queued the payload with
`wf_note(..., WF_DYN)`.  This is required to avoid the same E505 being
reported twice (the signature walk and the drain).  Consequence: a `TY_DYN`
built by any path other than the constructor (a future instantiation that
substitutes a type parameter into the payload, or a type read back from an
interface) is not wf-checked by `wf_check`, and the substituted payload of a
generic `dyn_ref(a, R(T))` is not re-checked at instantiation — the same
limit M4b already has for any generic signature (its SW-2 carry, ISS-683).

---

## Carries

| For | Carry |
|---|---|
| M5 | `DynOutlives` obligations are data, read with `gen_dyn_obligations(g, fn, &out)`; M4 checks no region. `MC-1` (static bound of `dyn_own(R)`) and `MC-2` (enclosing-decl key) are open. `Vtable.has_drop` is computed for every kind from the payload's `Drop` satisfaction; only `DYN_OWN` has a drop entry per §5. `dyn_consumes` is true only for `(DYN_OWN, SELF_OWN)`. |
| M5 | Thread bounds are asked as `req_holds(PR_SEND/PR_SYNC, source type)` which reaches `GenHooks.send_sync` through `req_builtin`; the permissive default answers true until M5 installs the table (`reqs_reg.c:321-351`). |
| M6 | `dyn_vtable(g, env, r, payload)` gives `ents[]` in operation order with `fn` from `Sat.binds` and `self` from `ReqOp.self`; a missing bind gives `fn == NULL`. `Vtable` must be lowered to the constant two-word pair + vtable (no type tag, Q154). `dyn_reborrow_type` returns NULL for `^` on `dyn_ref`; the caller reports E003. |
| M4d | D11/D12 fixtures need `dyn_coerce`, `dyn_can_call` and reborrow wired into the checker; `dyn_coerce` is not called anywhere yet (no E300/E003 from it). The two `// skip:` fixtures are now unskipped and pass; the `dyn_payload_wf` fixture was amended to write its payload (SI-048, below). |
| M4d/M5 | `MC-2`: the enclosing declaration of an obligation should come from the `Tc` in hand (`g->tcx->fn`) or an explicit parameter, not only `curenv`. |

---

## Checked and found conforming

- **Object safety (`dynobj_safe.c`)** — `test_dyn_safe` (all pass):
  Writer-shaped requirement with `ref`/`mut`/`own` receiver operations is safe
  with `why == OBJ_OK`; a lifetime parameter on an operation is allowed; a
  `PartialEq`-shaped operation (`other: ref(T)`) and a result mentioning `T`
  are `OBJ_T_NOT_RECEIVER` at the right `bad_op`; an operation's own type
  parameter or `const` parameter is `OBJ_OWN_PARAMS`; an operation's own
  requirement constraint is `OBJ_OWN_CONSTRAINT` with `bad_op == 1`; a
  two-type-parameter requirement is `OBJ_MULTI_PARAM_REQ`; `self: T` by value
  and `self: ref(i32)` are `OBJ_T_NOT_RECEIVER`; `r == 0` is refused.
  Probes: prelude `PartialEq` gives E505 naming `equals`; a two-parameter
  requirement gives E505 "exactly one type parameter"; an operation with
  `(U: type, self: ref(T), x: U)` gives E505 `own type or const parameters`;
  a non-requirement gives E505.
- **Receiver table (`dynobj_call.c`)** — `test_dyn_call` checks the full
  `Kind × binding × SelfMode` matrix (`SELF_NONE`, `SELF_REF`, `SELF_MUT`,
  `SELF_OWN`, `SELF_VAL`): `dyn_ref` ref only; `dyn_mut` ref+mut; `dyn_own`
  ref and own always, mut only on `var`; by-value and no-receiver ops callable
  through none.  Forming an object whose mode cannot call some operation is
  not refused by `dyn_object_safe` or `dyn_coerce` (§5 "Forming an object is
  allowed even when its mode cannot call some of the operations").
- **Bounds (`dynobj_bounds.c`)** — `test_dyn_bounds`: `{}`→0, `Send`→`DB_SEND`,
  `Sync`→`DB_SYNC`, both→`DB_SEND|DB_SYNC` in either order, lifetime argument
  carried in `outlives` (NULL without one), an unrelated requirement and id 0
  contribute no bit.  `dynobj.h` defines no new bit; `aux = DynKind | bits << 2`
  is M3's encoding (`types.h:45`).  Covariance of `a` is M5's (borrow-checker
  §10.6); the file documents that no variance is stored.
- **Vtable (`dynobj_vtable.c`)** — `test_dyn_vtable`: resolve `R(payload)`
  through `req_resolve`; NULL without a satisfaction; entries in operation
  order 0,1,2 with the operation's receiver mode and the bound function from
  `Sat.binds`, even when binds were recorded out of order; a missing bind stays
  NULL; `has_drop` false, then true once a `Drop(payload)` satisfaction is in
  the table; a different payload has no vtable; a requirement with zero
  operations gives `n == 0`, `ents == NULL`; `r == 0` gives NULL.  `Vtable`
  carries no type identity (Q154).
- **Coercion (`dynobj_coerce.c`)** — `test_dyn_coerce` covers every enum
  value: `DCO_OK` for ref→dyn_ref, mut→dyn_mut, own→dyn_own; `DCO_MODE` for
  own→dyn_ref, own→dyn_mut, mut→dyn_ref, a non-borrow source, NULL source, a
  non-dyn target; `DCO_SHARED_TO_MUT` for ref→dyn_mut (Q27);
  `DCO_BORROW_IN_OWN` for ref/mut→dyn_own; `DCO_NOT_OBJECT_SAFE` for an
  object-unsafe requirement and for a non-requirement decl;
  `DCO_NO_SAT` for an unsatisfied `R(payload)`.  `DCO_BOUND` is reached by a
  failing `GenHooks.send_sync`; the hook is asked about the source
  (`ref(a, Point)`, `own(Point)`) with `PR_SEND` then `PR_SYNC`; both bits ask
  both.  One `DynOutlives` per `dyn_own(R + a)` coercion, carrying expression,
  payload, bound and position, accumulating across coercions and keyed by the
  enclosing definition when `curenv` is set; nothing recorded for a failed
  coercion nor for `dyn_own(R)` (that gap is MC-1).
- **Reborrow (`dynobj_reborrow.c`)** — `test_dyn_reborrow`: `&` on dyn_ref,
  dyn_mut and dyn_own yields `dyn_ref`; `^` on dyn_mut and dyn_own yields
  `dyn_mut`; `^` on dyn_ref yields NULL (E003 at the caller); requirement
  decl, type arguments and `DB_SEND`/`DB_SYNC` bits are preserved; the new
  region is `b` (elided for NULL); a non-`TY_DYN` has no reborrow type;
  chained reborrows stay `dyn_ref`/`dyn_mut`.
- **Constructor (`dynobj_ctor.c`)** — probes with `safec --check`:
  `dyn_ref(a, Shape)`, `dyn_mut(a, Shape)`, `dyn_own(Shape)`,
  `dyn_own(Shape + Send + a)`, `dyn_own(Shape + Send + Sync + a)`,
  `dyn_ref(_, Shape)`, `dyn_own(Shape + static)`,
  `dyn_own(Shape + Send + static)`, `dyn_ref(a, Shape + Send)` are accepted
  (rc 0); `dyn_ref(a, PartialEq)` and `dyn_ref(a, Peq)` are E505 naming the
  operation; `dyn_ref(a, Two)` (two type parameters) E505; `dyn_ref(a, S)` for
  a struct E505 "not a requirement"; `dyn_own(Shape + Other)` E505 "not a
  requirement"; `dyn_own((...))`-shaped non-requirement is refused; `_` elides,
  `static` is the static lifetime.  The written payload is fed to
  `ty_elab` and queued `wf_note(..., WF_DYN)`.
- **`dyn_own(dyn_ref(a, R))`** (Q135: "There is no unsized `dyn R` type and no
  `own(dyn R)`"): the spec's ban is on an unsized object; `dyn_ref`/`dyn_mut`
  are sized two-pointer values, so `own(dyn_ref(a, R))` is an owned sized
  value, not the forbidden `own(dyn R)`.  `ty_ctor_dyn` does not special-case
  it; no M4c test claims otherwise.
- **Fixtures.** `tests/generics/err_e505_wf_alias_wf.sc`: the path already
  worked at base (one E505 for `Copy(String)` at the alias use); only the
  placeholder `// expect: E505 line 1` was wrong (now `line 11`) and `// skip:
  M4c` removed — it passes.  `err_e505_wf_dyn_payload_wf.sc` needed M4c: its
  placeholder had no payload written (`dyn_ref(a, Talk)`) and `// expect: E505
  line 1`; it now writes the payload (`dyn_ref(a, Talk(Cell(own(i32))))`,
  line 9) and expects E505 there — it passes.  Both edits only replace
  placeholder text; no fixture was weakened (the expected code is still
  exactly one E505).  Skips: 2 → 0 (conformance 1146+2 → 1148 passed).
- **Delta from the plan's interfaces.** `dynobj.h` is byte-for-byte the text
  of the plan's Interfaces section (25 lines), no signature changed.  The
  deltas are outside it and were needed for the constructor to be reachable:
  `prelude.c` registers the three `dyn_*` names as contextual constructors,
  `hir_build_ty.c` keeps `NK_DYN_BOUND` instead of mapping it to `HT_ERR`,
  `gen_hooks.c` installs `ty_ctor_dyn`, `check_wf.c` avoids a duplicate E505
  by not re-walking a `TY_DYN` payload, and `generics.h` gains the opaque
  `GenCtx.dynob` pointer behind `gen_dyn_obligations`.

---

## Test coverage gaps

- No unit test drives `ty_ctor_dyn` (it needs HIR nodes and the prelude);
  its coverage is the throwaway probes above and the two conformance fixtures.
- No unit test covers an obligation under the NULL key (MC-2) or a written
  payload mismatch in `dyn_coerce` (MC-3); both would fail today.
- No `tests/dynobj/` fixture is part of M4c (M4d D11/D12): E003 from
  `dyn_can_call` and the E300 boundaries of a `ref` → `dyn_mut` coercion are
  untested end to end until M4d wires the checker.
