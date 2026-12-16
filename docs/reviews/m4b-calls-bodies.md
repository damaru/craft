# Review B31: M4b generic calls, bodies, operation lookup, schemes

Reviewed: `compiler/src/sema/check_call.c`, `check_body.c`, `op_lookup.c`, `scheme.c`,
`solve_req.c`, `gen_hooks.c`, plus the `TcGenHooks` typedef they fill (`typer.h:39-49`) and what
calls them (`gen_driver.c`, `gen_stage.c`, `tc.c`'s `tc_param_route`, `unit.c`/`item_ty.c`, `call.c`,
`method.c`, `ty_ctor.c`), and the fixtures in `compiler/tests/generics/` they serve.

Authorities, in this order: `spec/language.md` §9.8, §7.1 and the annex rows Q93, Q99, Q100, Q109,
Q140, Q154; `spec/generics.md` §1 and §4; `spec/type-inference.md` §2 and §5; `spec/rules.md`
§H.4/§H.5 and §B.3; `spec/requirements.md` FR-22.1. The M4 plan's Requirements 13, 16, 17, 20–23
are treated as claims to be checked against those, not as an authority; where the plan and the spec
differ the difference is noted. Where the plan is silent (the primitive arithmetic satisfactions,
CB-3) the gap is recorded as a spec question, not silently decided.

Tests read alongside the code: every `tests/generics/ok_*` and `err_*` fixture that exercises a call,
a body, an operator on an abstract operand or a scheme (`ok_generic_fn_inferred`, `ok_add_constraint`,
`ok_index_value_read`, `ok_iterator_next`, `ok_for_constrained_param`, `ok_qualified_op`,
`ok_qualified_op_user_requirement`, `ok_scheme_arith`, `ok_scheme_two_instantiations`, `ok_scheme_eq`,
`ok_scheme_ord`, `err_e505_missing_sat`, `err_e505_where_failed`, `err_e505_float_ord`,
`err_e505_ptr_equals`, `err_e505_fnptr_equals`, `err_e505_cycle`, `err_e505_no_fallback_second_sat`,
`err_e505_scheme_arith`, `err_e505_not_iterable`, `err_e512_*`, `err_e300_unqualified_ambiguous`,
`err_e308_kind`, `err_e308_lifetime_arg`, `err_e309_partial_args`, `err_e311_scheme_field`,
`err_qualified_op_not_in_scope`, `err_typeof_*`).

Gates at review time (master `94d2610`, worktree `rev-calls`): `make -C compiler` clean
(`-std=c11 -Wall -Wextra -Wpedantic -Werror`, ASan/UBSan); `make -C compiler test` conformance
**1087 passed / 0 failed / 2 skipped** (both skipped are `// skip: M4c`: `err_e505_wf_alias_wf`,
`err_e505_wf_dyn_payload_wf`), cli **86 / 0**, build **18 / 0**, unit **142 PASS / 0 FAIL**;
`make -C compiler hdrcheck` exit 0 (116 headers). No compiler source was changed by this review;
the probes below are throwaway `.sc` files checked with `compiler/build/safec check`.

Counts: **1 high, 4 medium, 2 low**, plus the one still-open M4a carry (EB-6) that
changes an answer, the answer to the two-phase-install question, and the rekeying/spec questions.

---

## CB-1 (high) A `where` predicate whose argument is still an inference variable at the call is never checked; B08's solver is dead code

**Rule.** Plan Requirement 16: "each `where` predicate is checked with the concrete arguments (E505
naming requirement with arguments, failing clause, generic function and its definition, and the call
site)". `spec/generics.md` §1: an instantiation reports unsatisfied constraints (E505). A call whose
type argument is *inferred* is an instantiation like any other; `Q109` only says the type arguments
are all explicit or all omitted. `Q94`/§4: `f64` never satisfies `Ord`.

**Code.** `gcall_close` (`check_call.c:421-531`) walks the callee's `where` predicates, zonks each
substituted argument, and then:

```c
            else if (has_var(a))
                has_unknown = true;
...
        /* An error in an argument was already reported; a variable is for
           inference to solve (B08's OB_REQ handler, M3's E311). */
        if (bad_err || has_unknown)
            continue;
```

(`check_call.c:461-469`.) The comment names the safety net: B08's `OB_REQ` obligation handler
(`solve_req.c`). `solve_req.c` implements it — `req_ob` resolves a concrete tuple and reports E505
through `diag_unsat` (`solve_req.c:111-125`), and improves a determining tuple (`:89-101`) — but
**nothing installs the handler and nothing defers an obligation**: `solve_req_install` (`:128-137`)
and `solve_req_defer` (`:139-168`) have no caller anywhere in `compiler/src/` (grep for both names
finds only `generics.h:320,326` and the definitions; no `OB_REQ` obligation is created by M3 either:
`grep OB_REQ compiler/src/sema` matches `infer.h:15`, `infer.c:157`, `check_call.c:467` and
`solve_req.c` only). So a predicate skipped at `check_call.c:468` is skipped for good: when
inference later solves the variable, no one re-asks. The scheme path has the identical hole in
`scheme_check_preds` (`scheme.c:654-662`: "Still a variable: … until the m4b-solve branch merges it
is left to the end of inference, where an unresolved variable is M3's E311" — but the variable *is*
resolved, so E311 never fires either).

**Why it differs.** The two cases the comment conflates are different: a variable that inference
*never* solves is E311, and a variable that inference solves to a type failing the predicate is E505.
Only the first can be left to M3.

**Repro** (verified; `safec check`, exit code in brackets):

```safec
// A. a user requirement, inferred from an integer literal: accepted [0]
requirement Chk(T: type) { fn lt(a: ref(T), b: ref(T)) -> bool; }
fn need(T: type, x: T) -> T where Chk(T) { return x; }
fn main() -> i32 { const r: i32 = need(3); return r; }        // no E505
//   the explicit form need(i32, 3) reports E505: no satisfaction of Chk(i32) [1]
//   and `var x: i32 = 3; need(x)` also reports it [1]

// B. the same for the shipped Ord rule (the fixture uses the explicit form)
fn cmp(T: type, a: T, b: T) -> bool where Ord(T) { return a < b; }
fn main() -> i32 { const r: bool = cmp(1.5, 2.5); return 0; } // no E505
//   cmp(f64, 1.5, 2.5)  -> E505: no satisfaction of Ord(f64)   [1]  (err_e505_float_ord.sc)
//   var a: f64 = 1.5; … cmp(a, b) -> E505: no satisfaction of Ord(f64) [1]
```

Case B is the exact content of `err_e505_float_ord.sc:12` (`max2(f64, a, b)`), reachable without
the explicit argument. The same function accepts `Ord`-less float code whenever a literal (whose type
is still a `?F` variable at the call) supplies the type argument.

**Test that hides it.** `ok_generic_fn_inferred.sc:12-13` covers the inferred path only for a
*satisfiable* predicate (`same(1, 2)` with `PartialEq(T)`, answered by the prelude); every E505
fixture uses an explicit type argument (`err_e505_missing_sat.sc:12`, `err_e505_float_ord.sc:12`,
`err_e505_no_fallback_second_sat.sc:19`, `err_e505_scheme_arith.sc:11`). No fixture calls a `where`
function with an omitted type argument and an unsatisfied constraint.

**Fix direction.** Either wire B08 (call `solve_req_install` where `check_one` installs the
environment and `solve_req_defer` for every predicate `gcall_close`/`scheme_check_preds` skips, so
the fixed point re-checks it), or record the predicate on the call node and check the zonked tuple at
`infer_finish`. Until one of the two is done, `check_call.c:466-469` and `scheme.c:657-662` should
not pretend the obligation is being retried.

---

## CB-2 (medium) A generalised private function loses the call-site plain-value check (E305, Q100) after its first call

**Rule.** `spec/type-inference.md` §5 and `spec/language.md` Q100: "A scheme variable that stands for
a whole parameter or return type is restricted to plain value types (§2, Q100): instantiating it
with a pointer, borrow, slice, string, trait-object or function type at a call is an error at the
call that asks for the mode to be written in the callee's signature". Plan Requirement 17 restates
it: "calls check only the predicates (type-inference.md §5, Q100)".

**Code.** `hooks_call` (`gen_hooks.c:555-570`) decides between the two call paths by *whether the
function now has parameters*:

```c
    if (gen_of(g, genh_decl(def)) && gen_of(g, genh_decl(def))->nparams)
        return generic_call(g, tc, e);
    return scheme_call(g, tc, e, def);
```

(`gen_hooks.c:567-569`.) The first call of an inferred private function finds the empty collected
`Generics` (`nparams == 0`), goes to `scheme_call`, generalises it (`scheme_of_fn`,
`scheme.c:535-575`), and there checks the plain-value rule with `plain_slots` (`gen_hooks.c:156-178`,
via M3's `tc_require_plain`) and customises the predicate note (`scheme_check_preds`). Every *later*
call finds `nparams > 0` — the generalised scheme is now indistinguishable from a declared generic
function — and goes to `generic_call` (`gen_hooks.c:391-553`), which coerces arguments but never
calls `plain_slots` or `tc_require_plain`; `gcall_inferred_e305` (`check_call.c:572-606`), the
function written for this check, has no caller at all (see CB-6).

**Repro** (verified):

```safec
fn id(x) { return x; }
fn main() -> i32 {
    const a: i32 = id(3);          // first call: generalises
    var v: i32 = 5;
    const r: ref(i32) = id(&v);    // second call: accepted [0]
    return a;
}
```

The same call as the *first* call reports both halves of the rule:

```
error: E305: argument 1 of 'id' has type 'ref(_, i32)', which is not a plain value; write the intended ownership or borrow type
error: E305: the result of 'id' has type 'ref(_, i32)', which is not a plain value; write the intended ownership or borrow type
```

The outcome depends on the order of the calls: the identical expression is E305 on the first call and
silent on the second. The same routing also swaps the E505 note: on later calls the inferred
predicates are reported as "required by the `where` clause of `id`" (`check_call.c:404-416`) although
the function wrote no `where`.

**Test that hides it.** There is no fixture for E305 at a call of a scheme at all (the `ok_scheme_*`
fixtures are all calls at plain types), and no fixture with two calls of one scheme where the second
is at a non-plain type.

**Fix direction.** Decide by the declaration (`inferred_private` / `genh_is_generic(def) == false`),
not by `gen->nparams`: a generalised private function should keep going through `scheme_call`
(or `plain_slots` should run on the `generic_call` path too, for every function whose signature
omits a type).

---

## CB-3 (medium) `req_builtin` answers `Add .. Rem` for every numeric type, so `Rem(f64)` is satisfied and the prelude's arithmetic satisfactions are bypassed

**Rule.** `spec/language.md` §7.1 defines `+ - * /` for the numeric types and `%` for the integer
types only; `spec/generics.md` §4 lists the mapping `+ - * / %` → `Add Sub Mul Div Rem` but does
**not** say which primitives satisfy them (see the spec question below). `compiler/prelude/floats.sc:3-7`
encodes the language rule: "f32 and f64 satisfy PartialEq, PartialOrd, Add, Sub, Mul and Div … They
satisfy no Rem either: `%` is defined for integers". Plan Requirement 10 enumerates the
compiler-provided answers as `Copy`, `Zeroable`, `Integer` and a plain enum's `PartialEq`/`Eq` —
arithmetic is not on that list.

**Code.** `req_builtin.c:82-89`:

```c
    case PR_ADD: case PR_SUB: case PR_MUL: case PR_DIV: case PR_REM:
        /* … Answering them for the numeric primitives … lets a generic
           or inferred scheme constrained by `Add(T)` be called at `i32` and
           friends (ISS-675 #5); no other concrete type satisfies them. */
        return ty_is_numeric(t);
```

`ty_is_numeric` is `ty_is_int || ty_is_float` (`types.c:428`), so `Rem(f32)` and `Rem(f64)` are
answered yes although no satisfaction for them exists anywhere (`grep "satisfy Rem" compiler/prelude`
lists the integer types only). `dispatch.c:242-250` consults `req_builtin` **before** the candidate
table, so the builtin answer also wins over the `satisfy Add(i32) { const add = i32_add; }` entries
`prelude/ints.sc:1250-1331` that ISS-674 added: those are still collected, coherence-checked and
dumped, but `req_resolve` never selects them — the builtin branch returns `RES_BUILTIN` with
`out_sat` left NULL (`dispatch.c:247-250`), so the host never hands out their bound operations
either.

**Repro** (verified):

```safec
fn rem_of(T: type, a: T, b: T) -> T where Rem(T) { return a % b; }
fn main() -> i32 {
    var a: f64 = 1.5; var b: f64 = 2.0;
    const r: f64 = rem_of(f64, a, b);   // accepted [0]; should be E505 (floats satisfy no Rem)
    return 0;
}
```

Also accepted through a scheme: `fn rem1(x) { return x % x; }` called with `1.5` produces no E505
(where `rem1` at a payload-less struct does report `E505: no satisfaction of Rem(W)`).

**Why it matters beyond the single requirement.** There are now two answers to "does `i32` satisfy
`Add`?" — the prelude satisfaction and the builtin — and they disagree on the domain. Because
`req_builtin_domain` (`req_builtin.c:95-112`) returns false for `Add..Rem`, nothing refuses a
`satisfy Rem(f64)` or `satisfy Add(i64)` in a prelude unit, and coherence will not report an
overlap with the builtin answer either (the builtin is not a `Sat`). The M4a review's note
(A34, "Judged not a defect" 1) explains why `req_builtin` comes first and why it is safe *only
because* `coh_add` refuses user satisfactions of the builtin requirements (`coherence.c:211`,
through `req_builtin_domain`); that invariant does not hold for `Add..Rem`.

**Spec question (carried from ISS-675).** The spec does not state that numeric primitives answer
`Add..Rem`; `spec/generics.md` §4's list of prelude satisfactions names `PartialEq`/`Eq`,
`PartialOrd`/`Ord` and the compound types, and stops. Someone must decide in `spec/generics.md`
(or `language.md` §9.8) whether the integers (and which floats, and which of the five) satisfy the
arithmetic requirements, and whether that answer is a prelude satisfaction (as the prelude now
writes) or a compiler-provided one (as `req_builtin` now answers). The code currently does both,
and `Rem(f64)` shows the difference.

**Fix direction.** One answer only: if the spec decides for compiler-provided arithmetic, drop the
prelude `satisfy Add/…` blocks (or keep them and remove the builtin branch); restrict `PR_REM` to
`ty_is_int`; and add `Add..Rem` to `req_builtin_domain` if they stay builtin, so a user or prelude
`satisfy` of them is E506 as it is for `Copy`.

---

## CB-4 (medium) The two-phase install is a three-phase install: the SatHost switches at the first generic item's declaration, not in `gen_check_unit`

**Question asked.** `gen_hooks_install` returns false while the requirement/satisfaction/instance
tables are empty so `gen_install` keeps M3's `sat_simple` host; `gen_prepare_unit` calls it again
before typeck and `gen_check_unit` installs `sat_host_install` after collecting. Is the state
coherent during typeck — M4 hooks with M3's legacy host?

**What the code does.** The intended split is written in `gen_driver.c:36-42`: "prepare installs M4's
TcGenHooks, while the table-backed SatHost waits for gen_check_unit so M3 types non-generic bodies
under its older sat_simple host … No hook path consults the SatHost during that window". That
sentence about the hooks is true (see below), but the timing is not:

1. `sema_check_unit` first elaborates *every* item of the unit (`unit.c:172-178`), then types bodies
   (`unit.c:180-181`).
2. Elaborating an item goes `demand` → `s->hooks.item_type` (`demand.c:97-98`) → `tc_item_type`,
   which at its end calls `TcGenHooks.check_item` for any generic item (`item_ty.c:522-523`).
3. M4's `hooks_check_item` (`gen_hooks.c:98-112`) does:

```c
    if (gen_hooks_install(g))
        (void)sat_host_install(g);
```

   `gen_hooks_install` (`gen_hooks.c:574-597`) returns true as soon as any of `req_count`,
   `sattab_count`, `inst_count` is non-zero, which after `gen_prepare_unit` it always is when the
   prelude is loaded. So the **first generic item** of the unit installs `gen_sat_host` and the
   ParamOracle (`sat_host.c:137-148`) in the middle of the declaration sweep — *before* M3 types a
   single body of the unit.

So the state during typeck is either

- **M4 hooks + M4 SatHost + ParamOracle** for the whole body pass, whenever the unit declares at
  least one generic item (the common case), or
- **M4 hooks + M3 `sat_simple` host, no ParamOracle** for the whole body pass, when the unit
  declares none.

**Is it coherent?** In the narrow sense yes: nothing in M4's hooks answers through the SatHost —
`hooks_call` goes `generic_call`/`scheme_call` → `gcall_close` → `req_resolve`/`env_has` directly
(`check_call.c:471-478`), `param_use` reads the `Env` facts (`op_lookup.c:396-421`), `check_item`
installs the host before checking a generic body, and `ctor_dyn` is NULL so `ty_ctor.c:343-347`
answers E399. A concrete `==` inside a checked argument (`coerce_args` → `tc_coerce`, or the
`check_expr(arg, NULL)` catch-all at `gen_hooks.c:143, 531`) does reach `tc_sat_query`, but by then
`check_item` has already installed the M4 host for any unit that has a generic item. The ParamOracle
is only needed for `TY_PARAM` leaves, which a non-generic body does not have.

**Why it is still a finding.** (a) The documented transition point is wrong: the code's own comment
(`gen_driver.c:36-42`) and the plan's B17/B18 rows describe a state (M4 hooks with M3's host for all
of typeck) that no unit with a generic item is ever in. (b) Whether a body is answered by M4's tables
or by `sat_simple` — which scans only `tc->unit->items` and the builtin host (`sat_simple.c:15-20, 96-125`) — depends on an unrelated declaration elsewhere in the unit, not on any property of the
body; the two hosts disagree about satisfactions written in another unit of the same program and
about imports. (c) There is no test that pins either state; no test asserts `tc_sat_host(g->tcx) ==
&gen_sat_host` after `gen_prepare_unit`, and EB-4's `install_sets_both` test from the M4a review was
not added.

**Fix direction.** Make the point explicit instead of incidental: either install the host in
`gen_prepare_unit` (after collection) and delete the call from `hooks_check_item`, or leave it to
`gen_check_unit` and make `check_item` refuse to run before it (return false and let the body be
typed later). Either way `gen_driver.c`'s ordering note should say what the code does, and a unit
test should pin which host is current after prepare.

**Side note (same predicate).** `gen_hooks_install`'s "collected yet" test is
`req_count == 0 && sattab_count == 0 && inst_count == 0`. That is really "the prelude has been
prepared" — a session that checks a unit without the prelude (or a fixture with no requirements)
keeps M3's default hooks, and every generic call there is M3's internal E399, not a diagnostic about
the program. Worth a comment or an explicit `collected` flag on `GenCtx`.

---

## CB-5 (medium) An unqualified requirement operation is never resolved; only the qualified form works

**Rule.** Plan Requirement 13/21: an unqualified requirement operation "is in scope only when no
other name in scope has that spelling (Q93, generics.md §4); the qualified form `R.op` always
works". `spec/generics.md` §4: "the unqualified name is in scope inside a body constrained by the
requirement only when no other name in scope has that spelling".

**Code.** `op_lookup.c`'s `method_use` (`:481-529`) resolves an operation only when the call has
already been turned into a callee by M2/M3 (`qualified_op`, `:457-477`, or an `HX_DEF` the resolver
built). A requirement's operation member is not a name in module scope, so an unqualified
`speak(x)` never reaches the hook: M2/M3's resolver reports E200. The positive half of Q93 is
missing; only the negative half (through the collision case) is tested.

**Repro** (verified):

```safec
requirement Talk(T: type) { fn speak(self: ref(T)) -> i32; }
fn f(T: type, x: T) -> i32 where Talk(T) { return speak(&x); }   // E200: unresolved name 'speak'
fn main() -> i32 { return 0; }
```

`Talk.speak(&x)` in the same body is accepted [0]. The shipped fixture says so in its own header:
`err_e300_unqualified_ambiguous.sc:3-7` — "(The defect: the requirement's own operation is not
reachable at all, even unqualified with no collision: E200.)".

**Why it is a finding and not a plan gap.** Requirement 13 and 21 both state the positive rule, and
the plan's B21 row asks for `unqualified_ambiguous` *and* the qualified case; only the E512 path of
`method_use` (two constraints declaring the same spelling, `op_lookup.c:520-523`) implements the
ambiguity answer for a name that *is* resolvable. The silence is a missing feature, not a decision
recorded anywhere.

**Fix direction.** Resolve an unqualified call name in a generic body through
`collect_hits(name = sym, want_req = 0)` first (it already implements "one hit = the answer, two =
E512 asks for `R.op`"), before M3 reports E200 — i.e. as a fallback in `call.c`/`resolve` when
ordinary lookup fails inside a generic `Env`, or as an `HX_QUAL`-less form `hooks_call` handles.

---

## CB-6 (low) Four exported entry points have no caller; half of B16 and all of B08 are unreachable

Verified with `grep -rn '<name>' compiler/src` (only the declaration in `generics.h` and the
definition):

- `scheme_check_fn` (`scheme.c:577-622`, declared `generics.h:164`) — the definition-time E311
  half of Requirement 17. Its two errors are already produced by M3: `err_e311_scheme_field.sc`
  passes through M3's `report_stuck`, and a recursive inferred function reports E311 twice from M3
  (probe: `fn rec(x) { return rec(x); }` → two `E311: type cannot be inferred`; no fixture covers
  it). The function is harmless dead code today and will double-report if it is ever called without
  a guard.
- `gcall_inferred_e305` (`check_call.c:572-606`, `generics.h:237`) — superseded by `plain_slots`
  (`gen_hooks.c:156-178`), which is itself incomplete (CB-2).
- `solve_req_install` / `solve_req_defer` (`solve_req.c:128-137`, `:139-168`) — B08's whole solver;
  its absence is CB-1.

Either call them or delete them; a reader who trusts `generics.h:313-326` ("Install the OB_REQ
handler … The handler answers a requirement predicate once its arguments are concrete") believes a
safety net exists that does not.

---

## CB-7 (low) Stale comments and dead code inside the six files

1. **`gen_hooks.c:38-40` and `:594`** say the `param_use` fallback is "at the bottom of this file" /
   "see the fallback below". There is no fallback; it was deleted when B09 landed (the ISS-671 note
   asked for that). `h->param_use = gen_param_use` is the only implementation.
2. **`deref_use` (`op_lookup.c:685-696`)** calls `hit_in_kind(g, env, param, order[i], 0, &one)` in
   an `if` whose body is empty and whose comment admits it does nothing ("hit_in_kind needs a
   name"), then recomputes the same scan. With `name == 0`, `collect_hits` treats "any operation of
   the requirement" as a hit, so the probe is not even the zero it looks like — it is a wasted scan
   per `*p`. Delete the first call and the `|| nf`.
3. **Double `body_keyed`.** `hit_result` rekeys (`op_lookup.c:371-378`) and `gen_param_use` rekeys
   again on the way out (`:763`). The second application is a no-op only because an M3-keyed
   parameter's `decl` is the parameter's `HirDef` and never the `Generics` owner; it is not free
   (a full `ty_apply` per call) and it hides which layer owns the keying.
4. **`collect_req.c:43-46`** still says an operand over a requirement's abstract parameter "answers
   with M3's default E399 — until those land [B09/B17]"; they landed. Not one of the six files, but
   read by anyone working on `op_lookup.c`.

---

## Requirement by requirement

Each row states what the code does, with the file, function and line, and whether it matches.

| # | What the spec/plan asks | Where the code does it | Verdict |
|---|---|---|---|
| **13** | Generic bodies, satisfaction bodies and bound functions of generic satisfactions are checked once with abstract parameters (Q99); only constraint operations, moves, borrows and construction on `T`; anything else E512 naming operation, parameter and constraints in scope; `x.m()` on `T` E512; unqualified op in scope when unambiguous (Q93) | `check_body.c:195-231` `gen_check_body` (only `gen->nparams > 0`, `:210-212`; bound functions of a satisfaction in the satisfaction's env, `:217-228`); env built by `gen_body_env` (`:127-154`) with `add_method_implied` (`:85-125`); installed on both channels and restored in `check_one` (`:173-193`); E512 text and notes in `op_lookup.c:170-192` (`gen_e512`); `x.m()` E512 through `method_use` when `nf == 0` (`:516-519`); E321 for a `Deref`-declaring type with a `self` method is emitted once (`deref_check_self_methods`, `generics.h:277`, fixture `err_e321_deref_self_method.sc`) | **Matches**, except the unqualified spelling (CB-5). The body is checked once and never per instantiation: nothing in `check_body.c` reads `InstTable`. |
| **14** | Environment = `where` + prerequisite closure + implied bounds (methods of `S`, satisfactions whose first argument is `S(params)`), nowhere else | `gen_body_env` (`check_body.c:127-154`), `add_method_implied` (`:85-125`), `env_new`/`env_add_implied` (`env.c`); `op_lookup.c:74-86` `body_env` reads `tc_genv` first, `GenCtx.curenv` second, and derives from `tc->fn` for a free generic function M3 types itself | Matches (reviewed in A34 for `Env`; the call sites here are right). |
| **15** | Well-formedness is B07's (`check_wf.c`); bodies drain the queue | `wf_drain` after each body (`check_body.c:189`); `normalize_arg` fallback for abstract args (`check_wf.c:134-159`) | Out of these files; not re-reviewed here. |
| **16** | Type/const arguments all explicit or all inferred (E309/E308/E300, Q109); explicit lifetime arg E308; each `where` predicate checked, E505 naming requirement, arguments, failing clause, function and definition, call site; E500 with a mode is M7's; an instantiation never reports a body error | `gcall_open` (`check_call.c:162-326`): E308 for `TA_REGION` (`:187-197`), E308 wrong kind (`:283-310`), E309/E300 from `nexp` vs `own_n` (`:226-245`); argument typing and arity E300 in `gen_hooks.c:411-553` (`:511-515`); `gcall_close` (`:421-531`) with `call_e505` (`:389-419`) through `diag_unsat`; instantiation interned with erased type args and const args (`:484-529`, `inst_intern`) | **Partially**: explicit-argument checking, the concrete-predicate check, the notes and the interning match (fixtures `err_e308_*`, `err_e309_partial_args`, `err_e505_missing_sat`, `err_e505_where_failed`). Predicates whose argument is an open variable are never checked (CB-1). |
| **17** | A private `fn` with omitted types is a scheme: obligations become inferred `where`, the body is checked once, `HasField`/`HasMethod` on an unconstrained variable is E311, calls check only the predicates (Q100) | `scheme.c`: `scheme_generalise` (`:451-506`), `scheme_of_fn` (`:535-575`, generalises on first call, `hir_zonk` rewrites the unit `:572-573`), recursive schemes stay monomorphic (`scheme_recursive` `:508-516`, `gen_hooks.c:216-220`), inferred predicates from `HK_REQCALL`s mentioning a scheme variable (`scan_reqcall` `:285-310`, deduplicated in `pred_add` `:238-279`); `scheme_check_preds` (`:626-676`); `plain_slots` + `tc_require_plain` at the call (`gen_hooks.c:156-178`) | **Partially**: generalisation, multi-instantiation (`ok_scheme_two_instantiations.sc`), inferred operators (`ok_scheme_arith.sc`, `err_e505_scheme_arith.sc`) and the definition-time E311 (through M3) work. The call-site E305 is only on the first call (CB-2); `scheme_check_fn` is dead (CB-6); E311 has no fixture of its own beyond the stuck field. |
| **20** | The SatHost answers H.4's four values; the one query exception is the `Iterator` test (Q185) | M4a's `sat_host.c`, reviewed in A34. This review's part is installing it (`sat_host.c:137-148`, `gen_hooks.c:108-109`, `gen_driver.c:402-403`) | Matches at this seam; the install timing is CB-4, and the `SatResult` vocabulary still cannot carry a cycle or the failing clause on the operator path (EB-3's remainder, below). |
| **21** | Operators, indexing, `for`, `Deref`, method calls on an abstract operand reach `param_use`; answered from the environment: constraint operation (qualified always, unqualified when unambiguous) or the operator's requirement; anything else E512; `ptr`/fn values keep the built-in `==` and have no `PartialEq` (E505) | `gen_hooks.c:594` installs `gen_param_use` (`op_lookup.c:719-764`); `binary_use` (`:531-575`, mapping table `:540-560`), `unary_use` (`:577-590`, always E512: no unbound/unary requirement exists, decision 11), `index_use` (`:592-637`, the four `Index*` in order, `:594`, then any `get`), `for_use` (`:639-677`), `deref_use` (`:679-713`, result peeled of its borrow `:701-703`), `method_use` (`:481-529`, ambiguity E512 `:196-227`) | **Partially**: operator/index/for/deref routes and their E512s match (fixtures `err_e512_*`, `err_for_no_constraint`, `ok_index_*`, `ok_for_constrained_param`, `ok_deref_generic_guard`); the unqualified spelling is missing (CB-5); `where Rem(T)` at floats is over-answered by the builtin (CB-3). |
| **22** | A determining requirement improves the rest of the tuple; recursion through the `where` chain; two or no candidates: no improvement | `req_improve` + `sat_host.c:76-89` for the host path (A33 reviewed the recursion, its limits and the two-candidate gap CD-7); the solver's copy `solve_req.c:89-101` is dead (CB-1) | Matches for the host path; the improvement inside a deferred predicate is unreachable. |
| **23** | A type that satisfies `Deref` and declares a `self` method is E321 at the method | `decl_rules` (`deref_check_self_methods`, `generics.h:277`), not in these six files; ISS-675 #3 made it once per method | Matches (`err_e321_deref_self_method.sc`). |
| **Q99** | One generics mechanism; bodies checked once at definition; instantiations report only constraints | `check_body.c` never walks instantiations; `gen_hooks.c` checks concrete instantiations only through `gcall_close`'s `where`s (`check_call.c:435-480`) | Matches in structure; the open-variable hole (CB-1) means some constraint reports are missing, never body errors. |

**Bridges and hacks in these files, named.** (1) the two parameter keyings are reconciled at every
boundary: `gcall_open` binds *both* keys for every parameter (`check_call.c:316-323`, plus the
"method's own parameter is keyed `(param def, 0)`" guess at `:33-36` and `gen_hooks.c:430-437`),
the environment is compared in the elaborated keying and re-tried normalised (three copies of the
M3→M4 map, above), and `op_lookup.c` maps M4→M3 with `body_param_def`; (2) `hooks_call` decides
"generic or scheme" by `gen->nparams`, not by declaration (CB-2); (3) `gen_hooks_install` uses
"any table non-empty" as its "collected" flag (CB-4's side note); (4) `plain_slots` re-walks the
declaration's parameters to decide which instantiations a signature omitted (`gen_hooks.c:156-178`)
— the same walk `gcall_inferred_e305` does and `sig_vars` does; (5) `op_shape` (`op_lookup.c:267-291`)
is a second, hard-coded answer for five prelude requirement families when the collected signature is
absent (unit fixtures, and imported requirements, ISS-671.5); (6) `hooks_check_item` installs the
SatHost as a side effect (CB-4).

**Deferred to later milestones, not defects here.** `ctor_dyn` and the trait-object constructors
(M4c); the `SatPair` lifetime comparison and elision of requirement-operation signatures (M5,
`unit_checks` e22 — M4 records the pairs); `E500` clauses with a mode and law proofs (M7); emission
and linkage of instances (M6 reads `InstTable`); const inference from a `[N]T` argument
(`check_call.c:95-101`); `unsafe`-only `Send`/`Sync` and `ADF_SEND`/`ADF_SYNC` (M5).

---

## The two install phases: is the state coherent during typeck?

Short answer: **coherent in what the hooks ask, not coherent in when the host changes.** The
evidence is in CB-4. In one place:

- Before `gen_prepare_unit`: no tables, no hooks, `sat_simple` host. `gen_hooks_install` returns
  false at `gen_hooks.c:586-587`, so `gen_install` (`gen_stage.c:178-179`) and `gen_prepare_unit`
  (`gen_driver.c:392`) leave M3's defaults in place for the length of resolve/elaboration.
- After `gen_prepare_unit`, before the first generic item: **M4 hooks, `sat_simple` host, no
  ParamOracle**. Any body in a unit with no generic item is typed here. Nothing M4 does in this
  window consults the SatHost (`gcall_close` uses `req_resolve`/`env_has`; `param_use` uses the
  `Env`; `ctor_dyn` is NULL), so the mixed state is sound — it is just not the state the plan
  describes as the whole of typeck.
- At the first generic item's `check_item` (`item_ty.c:522-523` → `gen_hooks.c:108-109`):
  **M4 hooks, M4 SatHost, ParamOracle**. From here to the end of the unit's typeck, non-generic
  bodies are typed under M4's host, contrary to `gen_driver.c:36-42` ("so M3 types non-generic
  bodies under its older sat_simple host").
- `gen_check_unit` (`gen_driver.c:396-410`) re-installs both (idempotent) and runs the declaration
  rules, satisfaction checks, wf, `wf_drain` and `gen_check_bodies_unit`. A generic body typed
  once by `check_item` is skipped by `tc_check_fn_body`'s state guard (`body_done`,
  `body.c:25-28`, tested at `:46-47`) when `gen_check_bodies_unit` reaches it, so "checked once" holds.

`sat_host_install` is now atomic (`sat_host.c:137-148` returns false before touching anything when
`g->tcx` is NULL), so the M4a review's EB-4 trap (oracle without host) is closed.

---

## ISS-674's rekeying fix and the bridge debt that remains

**What the fix did.** ISS-674 #2 was "operation results mentioning a parameter fail to unify with
themselves (E300 'T' with 'T')": the environment facts are keyed by M4's `(Generics owner, position
in Generics.params)` while M3 elaborates types keyed by `(parameter HirDef, per-kind index)`.
`op_lookup.c` now rekeys *outward*, from M4's key to M3's, in `body_param_def` (`:300-330`) and
`body_keyed` (`:340-369`), and every result path goes through `hit_result` (`:371-378`, which calls
it once) and `gen_param_use` (`:763`, which calls it again — CB-7.3). The merge of ISS-674 and
ISS-675 left **one** `body_keyed` implementation used by every call site in the file (`hit_result`
at `:377`, `for_use` at `:668,673`, `deref_use` at `:707`, `gen_param_use` at `:763`); the
duplicate the ISS-675 note describes was removed. `body_keyed` needs the HIR parameter declaration
to map index → `HirDef`, and returns NULL (leaves the type M4-keyed) for a satisfaction's
synthesized parameters (`:312-317`) — the comment says so, and no fixture covers a satisfaction
bound function returning a parameter.

**What is still bridged, and three copies of it.** The opposite direction — M3 key → M4 key, needed
when an elaborated body type is compared with an `Env` fact — is still written three times, with
identical bodies:

- `check_wf.c:134-159` `normalize_arg`
- `check_call.c:334-360` `normalize_arg` (used by `env_holds`, `:362-382`, for a generic body
  calling another generic with an abstract argument)
- `op_lookup.c:133-159` `normalize_param` (used by `fact_on`, `:162-166`, for every fact lookup)

plus the inbound direction in `collect.h:11-22` `collect_rekey`, which is the only one that knows
about `CollectPK`. The cost is not just lines: each copy is a *silent fallback* — the comparison is
first tried in the elaborated keying and re-tried in the normalised one
(`check_wf.c:328-341`, `check_call.c:362-382`), so a mistake in one copy shows up as a missing
fact/E505 rather than as a wrong answer, and a fourth caller will copy one of the three.

The ISS-674 closing note predicted this: "the keying insight here (rekey at the boundary instead of
bridging in three places) is worth remembering for M4c/M5 — `collect_rekey` and the
`check_wf`/`op_lookup` bridges should eventually be replaced by one canonical keying." Nothing in
M4b paid that down; the debt is now visibly **three M3→M4 copies + one M4→M3 helper**, with
`body_param_def` being the only place that walks HIR declarations to recover a key. Recommend one
header-level `key_to_m4(g, e, t)` / `key_to_m3(g, e, t)` pair (the `body_keyed` pair is close to
ready) and deleting the three copies in M4c.

Related, still open: `collect.h:21-22` documents that composite `CONST_NEUTRAL` normal forms
(`[N - 1]T`) are not rekeyed (ISS-671 item 6), so a generic expression over a const parameter keeps
the old keying in that position.

---

## ISS-675's scheme change and the open spec question

**What changed.** `scheme_of_fn` (`scheme.c:535-575`) now treats an empty collected `Generics` as
"not generalised yet" (`:549-558` — the ISS-675 #5 fix: before it, the empty entry was taken as
"already done" and every call unified monomorphically, so a second call at another type was E300).
The inferred `where` predicates come from the body's `HK_REQCALL`s that mention a scheme variable
(`scan_reqcall`, `:285-310`), which is how `fn double(x) { return x + x; }` gets `Add(T)`; the
arithmetic operators therefore generalise like `==` and `<` now, and each call instantiates with
fresh variables (`scheme_call`, `gen_hooks.c:203-258`).

**Two things to know about it.**

1. `scan_reqcall` (`scheme.c:285-310`) is the only source of inferred predicates, and it reads the
   `HK_REQCALL` nodes M3 built for operators/indexing/`Deref`. A requirement call M3 did not lower
   to `HK_REQCALL` (a plain method call on a scheme variable is a `HasMethod` obligation, E311;
   `scan_member` `:316-336`) cannot become a predicate. That is consistent with §5's list (`Req`
   obligations only), but it means "`x.m()` generalises to `where HasMethod`" is not a thing, which
   the header comment says correctly.
2. The generalisation happens on the *first call*, inside the caller's body check, and zonks the
   whole unit (`scheme.c:572-573`). The scheme's own body is not *re-checked* with `TY_PARAM`s
   afterwards (it is M3-typed once with the scheme variables, then skipped by `tc_check_fn_body`'s
   state guard, `body.c:46-47`, when `gen_check_bodies_unit` reaches it). That is fine as long as
   everything the body needed from the variable was an `HK_REQCALL` lifted into the `where` — and
   it is why CB-2's missing E305 on later calls is the only *check* that lives on the call side
   only.

**The open question.** ISS-675's closing note leaves one item: "confirm in
`spec/generics.md`/`rules.md` that the numeric primitives answer the arithmetic requirements
`Add`/`Sub`/`Mul`/`Div`/`Rem`, which the operator case of defect 5 relies on (the prelude now
declares the satisfactions, per ISS-674)". Reading the spec at `94d2610`: `spec/generics.md` §4
gives the operator→requirement table (`:77`) and the `_a < b_` lowering rules, and then enumerates
the prelude's primitive satisfactions in detail — `PartialEq`/`Eq` for integers, `bool`, `char`;
`PartialOrd`/`Ord` for integers and `char`; only `PartialEq`/`PartialOrd` for `f32`/`f64` — and
**says nothing about `Add..Rem`**. `spec/rules.md` does not mention them; `spec/requirements.md`
FR-22.4 only names the requirements. So the spec does *not* confirm the premise the scheme change
relies on, and the code has meanwhile answered the question twice, inconsistently (CB-3): the
prelude writes `satisfy Add..Rem` for the integers and `Add..Div` for `f32`/`f64`, while
`req_builtin.c:82-89` answers all five for `ty_is_numeric` (floats included, `Rem` included). One
of the two has to be deleted, and the surviving rule has to be written into `spec/generics.md` §4
next to the `PartialEq`/`Ord` paragraph.

---

## `gen_hooks.c`'s four seams

- **`check_item`** (`gen_hooks.c:98-112`). Answers "handled" after calling `gen_check_body`, so M3's
  `unit.c:139-140` gate (`item_generic(d) && !tc_genv(tc)`) keeps skipping generic bodies in the
  normal pass and `check_item` is the one place they are checked. It is also the place that switches
  the SatHost (CB-4), which a `check_item` should not be doing. Returning `true` for a generic
  `struct`/`enum` (no body) is harmless: `gen_check_body` returns 0 at `check_body.c:210-212`.
- **`call`** (`gen_hooks.c:555-570`): `generic_call` for anything with `nparams > 0`,
  `scheme_call` otherwise. The split by `nparams` is CB-2's root cause; by declaration intent it
  should be `genh_is_generic(def)` vs private inferred. `hooks_call` returns NULL for a callee that
  is not `HX_DEF`/`HX_QUAL` (a function-typed value), which lets M3's ordinary path handle it. The
  E308/E309/E300 diagnostics are split across `gen_hooks.c:422-491` (kind of the explicit argument,
  const evaluation E308) and `gcall_open` (`check_call.c:184-245`); the split works but means two
  places know the argument layout.
- **`param_use`** (`op_lookup.c:719-764`, installed at `gen_hooks.c:594`): no fallback (CB-7.1).
  Returns NULL only when the operand is no longer a parameter (`op_lookup.c:729-733`, so M3's own
  rule runs) or there is no `Tc`. A `recv` with an error returns `TY_ERR` (`:734-735`). The
  environment lookup order is `tc_genv` → `g->curenv` → `gen_body_env(g, tc->fn)`
  (`op_lookup.c:74-86`): the third leg is for the free generic function whose body M3 types itself
  (`unit.c`'s `item_generic` looks at the head only), and it allocates a fresh `Env` on *every*
  parameter use in such a body — correct, not free.
- **`ctor_dyn`** (`gen_hooks.c:593`): NULL until M4c's `dynobj_ctor.c`. With NULL, `ty_ctor.c:343-347`
  reports E399 "dynamic type constructor is not installed" for a `dyn_*` head; that is the same
  outcome as M3's default hook, so nothing regresses, and no `dyn_*` fixture exists yet.

`typer.h:39-49` still carries the `TcGenHooks` contract as M3 wrote it; `generics.h:125-133` repeats
the install contract. `typer.h:57-58`'s "the host reads the where-environment through `tc_genv`" is
still worded in terms of `tc_genv`, while `sat_host.c` and `req_builtin.c` read
`GenCtx.curenv` (EB-2 below).

---

## Carries

`~/.dhee/projects/safec-f78078e8af26/issues/items/ISS-650.md` (M4a carries) and `ISS-671.md`
(M4b collect carries), checked against the code at `94d2610`:

| Carry | Status at this commit | Evidence |
|---|---|---|
| **EB-2** two environment channels can diverge | **Fixed by convention.** Every site that sets `tc_genv` also calls `gen_set_env`: `check_body.c:183-191`, `collect_gen.c:394-427`, `collect_req.c:447-493`, `check_sat.c:470-474`. Readers prefer `tc_genv` and fall back to `curenv` (`op_lookup.c:74-86`, `scheme.c:637`). No single helper enforces the pairing — four hand-written save/restore pairs — and `typer.h:57-58` still names only `tc_genv`. | grep `tc_set_genv` / `gen_set_env` |
| **EB-3** `SatResult` cannot carry the failing clause or a cycle | **Fixed on the call and solver paths, open on the operator path.** `call_e505` (`check_call.c:389-419`) and `req_ob` (`solve_req.c:111-125`) build the E505 from the full `Resolution` through `diag_unsat`. Anything that goes through `tc_sat_query` — `==`/`<`/index/`for`/`Deref` on a concrete operand inside a body, and M3's own operator reports — still sees `SAT_NOMATCH`/`SAT_WHERE_FAILED` with `Resolution.failed` dropped (`sat_host.c:94-103`). | `sat_host.c:94-103` |
| **EB-4** `sat_host_install` half-installs | **Fixed.** `sat_host.c:137-140` returns false before `param_oracle_install` when `g->tcx` is NULL. The "install_sets_both" unit test A34 asked for was not added. | `sat_host.c:137-148` |
| **EB-5** `closure_walk` substitutes by index and ignores kind | **Still open.** `reqs_reg.c:253-263` binds every prerequisite parameter as `TA_TYPE`; a requirement with a `const`/lifetime parameter in a prerequisite chain is recorded unsubstituted. No fixture. | `reqs_reg.c:253-263` |
| **EB-6** `ADF_HAS_DROP` has no writer | **Still open, and it changes an answer.** `grep ADF_HAS_DROP compiler/src` → three readers in `traits.c` (`:80,155,229`) and no writer. A type with a `satisfy Drop` is still answered `Copy` and "needs no drop" by `req_builtin`'s delegation to `ty_is_copy`. See the repro below. | `traits.c:80`, `req_builtin.c:66-71` |
| **ISS-671.1** generic `satisfy`/alias names an unknown item gives no E200 | **Closed in practice**: M2's resolve reports `E200: unresolved name 'Bogus'` for `type A(T: type) = Bogus;` and for `satisfy(T: type) R(T) where Bogus(T)`. | probe |
| **ISS-671.2** generic method body skip | **Done**: `gen_check_body` (`check_body.c:195-231`) and `gen_check_bodies_unit` (`:233-251`); `add_method_implied` supplies S's `where` (`:85-125`). | `ok_methods_generic_type.sc` |
| **ISS-671.3** `ADF_HAS_DROP` writer | Same as EB-6, open. | |
| **ISS-671.4** `gen_free` teardown | **Done**: `gen_free` (`generics.h:114`), called from `gen_free_sema` (`gen_stage.c`). | |
| **ISS-671.5** imported requirement operation signatures are NULL | **Still open.** `collect_imported` (`collect_req.c:109-206`, comment `:50-53`, `:179-183`) leaves `ReqOp.sig == NULL` for a requirement read from `.sci`. `op_lookup.c`'s `op_result` (`:241-264`) then answers NULL for such an operation and `op_shape` (`:267-291`) knows only the prelude families, so an operation of an *imported user* requirement with a non-default result type reaches `method_use`'s `r == NULL` → `gen_e512(..., "method")` — a misleading E512 on correct code, or, if `op_shape` guesses, the wrong result type. | `collect_req.c:50-53` |
| **ISS-671.6** composite `CONST_NEUTRAL` not rekeyed | **Still open**, documented (`collect.h:21-22`). | |
| **ISS-671 note** duplicate `scheme_generalise` in `solve_req.c` | **Done**: `solve_req.c` no longer defines it; `scheme.c:451-506` is the only copy. | |
| **ISS-671 note** `gen_param_use` fallback in `gen_hooks.c` | **Done** (deleted); the two comments that mention it are stale (CB-7.1). | |

**EB-6 repro** (verified, exit 0):

```safec
struct P { x: i32 }
fn rel(self: mut(P)) { }
satisfy Drop(P) { const drop = rel; }
fn need(T: type, x: T) -> T where Copy(T) { return x; }
fn main() -> i32 {
    var p: P = P { x: 1 };
    var q: P = need(P, p);     // accepted; Q77: a type satisfying Drop is not Copy -> E505
    return q.x;
}
```

The satisfaction check itself passes (the bound `rel` matches `drop(self: mut(P))`), so the only
thing missing is the collector's `ADF_HAS_DROP` write — the exact dependency A34's EB-6 predicted
("It is an ordering requirement between two M4b tasks … until M4b's collector (`collect_sat`) sets
`ADF_HAS_DROP`"). `collect_sat` did not. It is the one carry on this list that makes the compiler
accept a program the spec rejects.

---

## Checked and found conforming

Each of these was read against the spec text, not against the comment.

- **E308 for an explicit lifetime argument** (`check_call.c:184-197` on the `TA_REGION` the hook
  builds for an `HT_LIFE` or a `DK_LPARAM` name, `gen_hooks.c:382-389, 466-471`): the lifetime
  consumes no parameter position (`gcall_open` `:187-197` counts it out of `nexp`; the hook's `pj`
  skips `GP_LIFETIME`, `gen_hooks.c:437-438`), matching `borrow-checker.md` §10.6. Fixture
  `err_e308_lifetime_arg.sc`.
- **Q109's all-or-none** (`gcall_open:219-245`): `first_explicit = gen->nhead` for a method, `own_n`
  counts own non-lifetime parameters, `nexp < own_n` is E309, `nexp > own_n` is E300. A plain
  function's parameters are all its own.
- **E308 for a wrong-kind explicit argument** is decided in two places that agree: a value where a
  type belongs (`gen_hooks.c:480-490`) and a type where a value belongs (`gen_hooks.c:521-527`), and
  a const that is not a constant expression (`:449-465`). Fixture `err_e308_kind.sc`.
- **The `where` check is not confused between concrete and abstract arguments** (`check_call.c:463-479`):
  any `TF_HAS_PARAM` argument goes to `env_holds` (`:362-382`), which compares in the environment's
  own keying (the `normalize_arg` fallback) and reports the "no satisfaction of R(T): `f` requires
  it" form (`:410-418`) rather than `diag_unsat`, which would name a satisfaction that does not
  exist.
- **Error suppression in a predicate**: an argument with an error is skipped (`check_call.c:459-460`)
  and a variable is skipped (`:461-462`) — the first is right (a second E505 on a broken type is
  noise); the second is CB-1.
- **Const parameters in the instantiation key** (`check_call.c:511-519`): a `const n` argument is
  part of the key, and an omitted one is a neutral term whose hash names the call site
  (`fresh_const_term`, `:102-110`), so two calls at different sites do not collide and two calls at
  the same site with an unsolved const do; the limitation (no const inference from a `[N]T`
  argument) is written down at `:95-101`.
- **The instantiation is interned only when every type argument is concrete** (`check_call.c:499-528`)
  and with erased types (`ty_zonk`); two calls that differ only in a const are two entries.
- **`deref_use` peels the operation's borrow** (`op_lookup.c:699-704`): `Deref.deref` returns
  `ref(a, U)` and `*p` is a place of type `U`; a requirement whose operation returns `U` directly is
  also accepted (the `return r` leg).
- **`index_use` prefers the four known requirements in a fixed order** (`:594`) and only then falls
  back to any requirement carrying a `get` operation (`:613-634`) — which is what makes a user
  requirement shaped like `Index` work when the prelude names are not bound (the fixture
  `ok_index_generic_types.sc` family).
- **`for_use` answers `Iterator` first, then `IntoIter` plus the matching `Iterator(I, T)` fact for
  the item type** (`:647-674`), which is ISS-675 #2's fix; `err_for_no_constraint.sc` still reports
  E512.
- **`gen_e512` names the operation, the abstract type and every constraint in scope** as notes
  (`op_lookup.c:170-192`), and the ambiguity form lists the candidate `R.op` spellings (`:196-227`).
  This is Requirement 13's E512 text.
- **Bodies are checked once and never per instantiation**: `check_body.c` never reads `InstTable`;
  `gcall_close` interns, it does not check a body.
- **`check_one` restores both environment channels on every exit** (`check_body.c:180-191`), so a
  nested `check_item` for another generic item cannot leak its environment into the outer body.
- **A generic method's implied bound** (`add_method_implied`, `:85-125`) reads the method's leading
  `nhead` parameters in the *head's* kind order and records an elided region for a lifetime
  parameter (`:116-118`), which is the region-erased comparison `env_has` needs.
- **The 142 unit tests and the 1087 conformance fixtures stay green** after the ISS-674/675 merges
  with no weak symbols or test-only branches in these six files.

---

## Test coverage gaps in the B22–B25, B33, B34 fixtures

Straight from the plan's rows and from what the findings above show is untested:

- **B22/B25 scheme E305 at a call** — no fixture calls a scheme with a borrow/own/ptr/slice/str/fn
  return or parameter, so CB-2 is invisible (and `gcall_inferred_e305` has no test).
- **B22 inferred type argument with an unsatisfied `where`** — every E505 fixture passes the type
  argument explicitly (CB-1). A fixture `err_e505_inferred_arg.sc` (`need(3)` for a user
  requirement, or `cmp(1.5, 2.5)` for `Ord`) would fail today.
- **B22 `where Rem(T)` at `f64`** and any test that distinguishes the `req_builtin` arithmetic answer
  from the prelude satisfactions (CB-3); nothing asserts `satisfy Rem(i32)` is selected at all.
- **B25 unused/unwired entry points** — `scheme_check_fn`'s recursive E311 branch has no fixture
  (`grep recursive tests/generics` is empty); `err_e311_scheme_field.sc` passes through M3.
- **B21 the unqualified requirement operation** — no positive fixture (`speak(x)` with one
  constraint) exists; the only unqualified fixture is the collision one, whose own comment records
  the E200 (CB-5).
- **B33/B29/Golden dumps** — `ok_inst_dump.sc` and `ok_reqs_dump.sc` cover the dump formats; there
  is no dump fixture for an instantiation of a *generalised scheme* (to see whether a scheme's
  instantiations appear in `InstTable` with name `T0` and its inferred `where`).
- **A generic satisfaction bound function returning a parameter** (the `body_param_def` NULL branch,
  `op_lookup.c:312-317`) — no fixture.
- **The SatHost state after `gen_prepare_unit`** — no unit test asserts which host is current
  (CB-4), and no test asserts `gen_hooks_install` is false on empty tables and true after one
  `satisfy`.
- **ISS-671 item 5** — no fixture uses a generic body constrained by an *imported* user requirement
  (only `.sci`-free source includes), so the NULL `ReqOp.sig` path is untested.
