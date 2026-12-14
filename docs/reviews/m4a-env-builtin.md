# Review A34: M4a assumption environment, compiler answers, SatHost

Reviewed: `compiler/src/sema/env.c`, `req_builtin.c`, `sat_host.c` (plus what they read and what reads
them: `reqs_reg.c`'s `req_closure`/`flags_for`/`gen_set_env`, `typer.h`'s `SatHost`/`TcGenHooks`/
`tc_set_genv` contract, `tc.c`'s `tc_set_sat_host`, `unit.c`'s generic-body gate, and the tests).

Authorities: `spec/generics.md` §1 (Q99, Q156, implied bounds, constraint propagation) and §4 (operator
requirements, `Integer`, compiler-provided `PartialEq`/`Eq`); `spec/language.md` §9.8 (E512, `Copy`/`Drop`
lists, Q77/Q184, "in a generic body an abstract `T` is assumed to need a drop"); Q179 (Integer), Q136
(plain enums); and M3's `SatHost` contract as written in `src/sema/typer.h` (Requests R2 and R5). Where
the M4 plan's Requirements 10, 13, 14, 20, 21 differ from those, the spec text wins and the difference is
noted.

Tests read: `tests/unit/test_req_{env,builtin,host}.c` and `test_req_diag.c` (the E506 text), with
`tests/unit/gfix.h` (which installs the ParamOracle in `fx_new` but installs the SatHost only in
`test_req_host.c`).

Gates at review time: `make -C compiler test-unit` 134 PASS / 0 FAIL; `make -C compiler test` conformance
846 passed / 0 failed, cli 84 / 0, build 13 / 0. No compiler source was changed by this review; the probes
are throwaway tests compiled in `/tmp` against `build/libcomp.a`.

Counts: **1 medium-high, 3 medium, 2 low**, plus the answer to the wiring question and a list of things
judged not to be defects (with the reasons, since several of them look like defects at first glance).

---

## EB-1 (medium-high) `gen_sat_host.op` dereferences a NULL `GenCtx` when the `TyCtx` is not registered

**Rule.** M3's contract (`typer.h:12-20`) is that `op` returns "the function a satisfaction binds to an
operation of the requirement" for a `sat` the same host produced, and the source comment
(`sat_host.c:26-28`) promises that a context can be installed without a shared mutable host record
"because the GenCtx is recovered from the TyCtx the caller passes".

**Code.** `host_query` guards its recovery (`sat_host.c:58`: `if (!g || !req) return SAT_NOMATCH;`), but
`host_op` does not:

```c
static const void *host_op(void *self, TyCtx *tc, const void *sat, Sym op_name) {
    ...
    r = req_get((GenCtx *)host_ctx(tc), s->req);      /* host_ctx may be NULL */
```

and `req_get` (`reqs_reg.c:130-134`) begins with `if (!g->reqs || …)`, a dereference of `g`.

**Why it differs.** `host_ctx` returns NULL in three reachable states: the host was never installed (the
state of the compiler today, EB-4), it was installed for another `TyCtx`, or `sat_host_forget` ran when the
`GenCtx` was freed (`gen_free` calls it, `reqs_reg.c:300-312`) while a `Sat*` from that context is still in
hand — exactly the "stale entry" case the comment at `sat_host.c:37-41` claims is impossible but then only
guards client-side, in `host_ctx`, not in `op`. The result is a crash, not a diagnostic, in a library whose
whole purpose is to answer safely from an empty table.

**Repro** (verified in `/tmp/m4aprobe/p2.c`; `gen_sat_host.op` with a `TyCtx` that was never installed):

```
src/sema/reqs_reg.c:131:11: runtime error: member access within null pointer of type 'const struct GenCtx'
exit=1
```

**Test that hides it.** `test_req_host.c:190-203` (`forgotten`) checks that `query` stops answering for a
forgotten `TyCtx` and never calls `op`.

**Fix.** `if (!g) return NULL;` in `host_op`, matching `host_query`. One line.

---

## EB-2 (medium) There are two environment channels and nothing ties them together; the host reads the one M3's contract does not nominate

**Rule.** `spec/language.md` §9.8 and `spec/generics.md` §1: a generic body is checked once with each
parameter abstract, and "the `where` constraints are all that is known about it". M3 named one seam
twice: `tc_set_genv`/`tc_genv` (`typer.h:51-56`, "Tc.genv is an opaque pointer to M4's
`Env` … M4's `gen_check_item` sets it and calls `tc_check_fn_body`") and, in the `SatHost` comment,
`typer.h:57-58`: "M4 request R5: `SatHost.query` may receive arguments with `TF_HAS_PARAM`; **the host reads
the where-environment through `tc_genv`**."

**Code.** `sat_host.c:63` and `req_builtin.c:121` read a *second* slot, `GenCtx.curenv`, through
`gen_env(g)` — set by `gen_set_env`, documented in `generics.h:69-72` as "the environment of the
definition being checked now". `tc_genv` is a per-`Tc` pointer; `GenCtx.curenv` is per-`GenCtx`. The host
cannot read `tc_genv` from the `TyCtx` it is given (`tc_genv` takes a `Tc*`, and `sat_host.c` receives a
`TyCtx*`), which is presumably why the second channel was added — but then the contract comment in
`typer.h` is stale, and M4b must set **both** pointers to the same `Env` for every generic body.

**Why it matters.** M3's own generic-body gate is on the *first* channel: `unit.c:152` skips a generic body
unless `tc_genv(tc)` is non-NULL. So the two channels fail in opposite directions and neither failure is
diagnosed:

- `tc_set_genv(env)` set, `gen_set_env` not: generic bodies are checked, and for every abstract leaf the
  environment looks empty — `env_has` fails everywhere, so `where Copy(T)` does not make `T` Copy, an
  abstract-tuple dispatch query answers "no satisfaction" (`dispatch.c:211`), and the body reports E505/E512
  on operations its constraints allow.
- `gen_set_env(env)` set, `tc_set_genv` not: bodies are silently not checked at all, which is the state
  today.

**Repro / test that hides it.** No test calls `tc_set_genv`; the unit tests drive `env_has`/`req_builtin`
directly, so the pairing is exercised by nothing. A one-line assertion in `gen_set_env` (or a single
`gen_set_env(Tc *, const Env *)` helper that writes both) plus a test that checks `tc_genv(tc) ==
gen_env(g)` after `gen_check_item` begins would pin it.

**Fix direction.** Either make M4b's `gen_check_item` call both setters through one function, or have
`GenCtx` cache the `Tc*` and let `gen_env` read `tc_genv`. Then correct `typer.h:57-58` (or M4b's use of
it), because as written the two documents disagree about which pointer is authoritative.

---

## EB-3 (medium) The `SatResult` vocabulary cannot express the two failures H.4 requires the diagnostic to name

**Rule.** `spec/rules.md` H.4 step 3: "if no candidate matches, or the only candidate's `where` clause
fails, the call is E505, naming the requirement, the arguments and, **in the second case, the failing
clause**"; "a resolution that reaches the same requirement and arguments again … is a cycle and is E505,
**which names the cycle**". H.7 asks for both satisfactions (or the missing one), their units and the
arguments.

**Code.** `sat_host.c:84-93`:

```c
    case RES_WHERE_FAILED: if (out_sat) *out_sat = res.sat; return SAT_WHERE_FAILED;
    ...
    case RES_CYCLE:
    case RES_NONE: break;
    }
    return SAT_NOMATCH;
```

`SAT_WHERE_FAILED` carries the candidate but not the failing predicate (`Resolution.failed` is dropped);
`RES_CYCLE` is flattened into `SAT_NOMATCH`, so a `for` loop over a cyclic chain cannot report the cycle at
all (see CD-4 in the A33 review). M3's `SatResult` is fixed and has no fourth field, so the host is not
"wrong" — but the consequence has to be written down where M4b will read it: **an E505 built from
`SAT_NOMATCH` or `SAT_WHERE_FAILED` alone under-reports what H.4/H.7 require.** M4b's call sites must keep
the `req_resolve` result (or re-resolve on failure) and report through `diag_unsat`; a wrapper that only
sees `SatResult` degrades every failure to "no satisfaction of R(…)".

**Why it is a finding and not a style note.** Requirement 20 of the plan describes the host as the thing
that "answers `query(R, args)` per H.4", and A20's own comment (`sat_host.c:8-28`) claims the four values
are the whole answer. They are not: H.4's step 3 has three distinguishable outcomes and H.7 wants a clause
in one of them. `test_req_host.c:129-146` shows the intended use (`sat != NULL`, "the candidate, for the
note") but no test asserts that the *clause* is available, and it is not.

**Fix direction (for M4b, no change now):** document in `reqs.h` next to `Resolution` that the SatHost is a
fast path and the diagnostic path is `req_resolve` + `diag_unsat`; and consider giving the host a
`SatResult`-shaped but wider answer through a second out parameter (not possible without changing M3's
enum, so the documentation route is the realistic one).

---

## EB-4 (medium) The wiring question: `sat_host_install` is never called, and if it is called in the wrong order it half-installs without a word

**Answer to the question asked.** Leaving the install to M4b is **safe for what M4a ships today**, and the
absence of the oracle does not change any answer that the tests would not see — but for a narrower reason
than "the tests install it themselves", and there is a trap worth recording.

What is true today, in order of the argument:

1. Nothing in `src/` calls `sat_host_install` (the only callers are `tests/unit/test_req_host.c:34,201`)
   and nothing calls `tc_set_sat_host` except `sat_host_install` (`tc.c:210-219`). So a real `safec` run
   keeps `sat_simple_host` (the level-0 per-unit host) and has **no ParamOracle** installed.
2. That state is *observable only through a generic body*, and no generic body is checked yet: M3 skips
   them unless `tc_genv(tc)` is set (`unit.c:139,152`), and `TcGenHooks.check_item` is still M3's default
   `tc.c:19-23` (returns false, "generic items are skipped until M4"). The real `gen_check_item` — the
   caller that would set the environment and therefore make the oracle's absence matter — is M4b's A-row.
3. Without the oracle, `ty_is_copy(T) = false`, `ty_is_zeroable(T) = false`, `ty_needs_drop(T) = true`
   (`req_builtin.c:115-131` with no environment). That is exactly §9.8's conservative reading ("in a
   generic body, an abstract `T` is assumed to need a drop"), so even if a parameter leaked into a
   non-generic check the answers would be the safe ones.
4. So: no soundness hole, and the 846 conformance tests still mean what they meant before M4a.

**The trap.** `sat_host_install` is not atomic:

```c
void sat_host_install(GenCtx *g) {
    ...
    if (g->tcx)
        tc_set_sat_host(g->tcx, &gen_sat_host);   /* silently skipped when tcx is NULL */
    param_oracle_install(g);                      /* always runs; uses g->tc */
}
```

(`sat_host.c:121-130`.) `GenCtx.tcx` is "set by gen_hooks.c; NULL in unit tests" (`generics.h:68`). A
`generics` plugin that installs before setting `g->tcx` — or a second `GenCtx` created for a `TyCtx` whose
plugin has not run — ends up with the **ParamOracle installed and the table host not**, i.e. exactly the
half-wired state of EB-2's first bullet: abstract leaves answered from the environment while every other
question goes to the level-0 host, which cannot see any `satisfy` item in the table. The compiler then
rejects correct generic code with E505 and no internal diagnostic.

**Why the suite cannot see it.** The fixture installs the oracle in `fx_new` (`gfix.h:739`) and the table
host only in `test_req_host.c`. Thirteen of the fourteen requirement tests therefore run in precisely the
half-wired state, but they call `env_has`/`req_builtin`/`req_resolve` directly instead of going through
M3's typer, so the level-0 host is never asked anything and the state is invisible. No test asserts that
`tc->sat == &gen_sat_host` after install, and no test asserts that install is idempotent or that a second
`GenCtx` for the same `TyCtx` replaces the mapping rather than stacking on it.

**Fix direction (M4b).** Make `sat_host_install` take the `Tc*` (or fail loudly when `g->tcx` is NULL),
and add a unit test `install_sets_both`: after `sat_host_install(g)`, `tc_sat_host(g->tcx) ==
&gen_sat_host` and `ty_is_copy(tc, T)` answers from `gen_env`. That single test closes both EB-2 and
EB-4's trap.

---

## EB-5 (low) The prerequisite closure substitutes by index and ignores the parameter's kind

**Rule.** `spec/generics.md` §1: a requirement's parameters are `T: type`, `a: lifetime` and `const n: T`
("applies to … requirements, operations of requirements and satisfactions"), and `spec/language.md` §9.8's
`where` sugar must work for all three kinds. Q94: a prerequisite chain is substituted with the arguments.

**Code.** `reqs_reg.c:251-259` (`closure_walk`), reached from `env_add` (`env.c:60-73`) for *every*
`where` predicate of a definition:

```c
    for (i = 0; i < req->gen.nparams && i < nargs; i++) {
        TyArg v;
        v.k = TA_TYPE;  v.ty = args[i];  v.rg = NULL;  v.term = NULL;   /* kind ignored */
        subst_bind(&sb, req->def, i, v);
    }
```

A lifetime or `const` parameter of the prerequisite requirement is therefore bound to a *type*. `ty_apply`
then refuses the substitution in a term position (`apply_ct` at `tyops_subst.c:90-102` leaves a `CONST_PARAM`
alone when the binding is not `TA_TERM`), so the fact is recorded with the requirement's own const
parameter still in it and never matches a concrete `env_has`. Compare `env_add_implied` (`env.c:92-151`),
which walks the parameter list by kind with three separate counters — the same file gets it right.

**Why it is low.** No prelude requirement in `reqs.h:38-46` has a lifetime or `const` parameter, and a user
requirement with one is legal but rare. The failure is silent (a missing prerequisite fact → E505 at the
use), not a wrong acceptance.

**Repro.** In the fixture, give a user requirement `S` a `const` parameter (`S(K: const)`), make `S` a
prerequisite of another requirement `R` (`requirement R(T) where S(T)`), build an environment from
`where S(3)`, and ask `env_has(…, S(<val 3>))`: it is false, because the recorded prerequisite still
carries `S`'s own const parameter. A `test_req_env.c` case next to `prerequisite_closure` (which uses a
one-type-parameter chain, `test_req_env.c:50-95`) would catch it.

---

## EB-6 (low) `Copy`/`needs-drop` answers depend on `ADF_HAS_DROP` being set before any query, and `req_builtin` never consults the `Drop` table it is reviewing

**Rule.** `spec/language.md` §9.8 (Q77): `Copy` excludes "**every type that satisfies `Drop`**", and a type
that satisfies `Drop` "is not `Copy`, is not `Zeroable`". §9.8 also defines `Drop` as a prelude
requirement whose satisfaction is written in the type's unit.

**Code.** `req_builtin` delegates every structural question to M3 (`ty_is_copy`, `ty_is_zeroable`,
`req_builtin.c:66-71`), and M3's answer for an ADT reads the declaration flag `ADF_HAS_DROP`
(`traits.c:80,155,229`). Nothing in M4a sets that flag: `coh_add` records a `Sat` of `Drop` in the
satisfaction table and stops there. So `Copy(Point)` where `satisfy Drop(Point)` exists in the unit is
answered **yes** by the compiler-provided path, and `needs_drop(Point)` is answered no, until M4b's
collector (`collect_sat`) sets `ADF_HAS_DROP` on the declaration.

**Why it is low.** It is an ordering requirement between two M4b tasks, not a defect in M4a's code, and the
`Drop` table is not even loaded in M4a's tests. It is on this list because the dependency is invisible from
the code: `req_builtin.c:7-27` presents itself as *the* answer for `Copy`, while one of `Copy`'s
exclusions (Q77's `Drop` list) lives in the other table, and the `Send`/`Sync` hook is the only
cross-table dependency the comment admits.

**Test that would pin it.** Extend `test_req_builtin.c:55-95`: `coh_add` a `Drop` satisfaction for a fresh
fieldless struct, assert that `req_builtin(PR_COPY, …)` is still `true` (the flag is the only thing M3
reads), then set `ADF_HAS_DROP` — what M4b's collector will do — and assert `!req_builtin(PR_COPY, …)` and
`!req_builtin(PR_ZEROABLE, …)`. The test records the ordering requirement where the next reader will find
it.

---

## Checked and found conforming

- **The environment is `where` + prerequisite closure** (`env.c:60-86`), and the closure is transitively
  substituted and deduplicated (`req_closure`, `reqs_reg.c:242-289`), which is Q94 and §1's "a constraint
  that implies a prerequisite needs no repetition". `test_req_env.c:50-95` pins `Ord → Eq → PartialEq` and
  `nfacts == 3`.
- **Implied bounds are narrow, and the code makes them opt-in.** `env_add_implied` substitutes the ADT's
  `where` with the application's arguments and records `self_adt`; it is called only by the method and
  satisfaction checkers, so §1's "inside the type's own methods and in satisfactions whose first argument
  is `S(params)` … nowhere else" is a property of the call sites, and `test_req_env.c:100-150` asserts the
  "nowhere else" half explicitly. Parameters are matched by kind with three counters (`env.c:108-133`) —
  correct.
- **Facts are compared region-erased** (`pred_same` uses `ty_erase`, `env.c:22-36`), which is what H.2 and
  §9.8 need; `test_req_env.c:154-178` pins `ref(a, i32) == ref(b, i32)`.
- **An abstract leaf is answered only from the environment**, never structurally (`req_builtin.c:61-63`),
  and `PQ_NEEDS_DROP = !Copy` matches §9.8's "a type that satisfies `Copy` does not need a drop" and "an
  abstract `T` is assumed to need a drop". `test_req_builtin.c:200-243` covers all three queries and the
  propagation into a holder type (`Box(T)`).
- **The provider domain and its E506s** match §4/Q136/Q179 exactly: `Copy`, `Zeroable`, `Integer` are the
  compiler's for every type they apply to (`req_builtin_domain` returns true unconditionally for those
  three, so even a blanket `satisfy(T) Copy(T)` is refused), and `PartialEq`/`Eq` only where a *plain*
  enum is — an enum with a payload is not in the domain (`req_builtin.c:87-104`,
  `test_req_builtin.c:130-149`). `Integer` excludes `bool`, `char`, `f32`, `f64` and includes the `c_*`
  types, as Q179 requires.
- **`Copy`'s structural list** is M3's and matches Q77 including the `no_copy` pragma (Q184), `own`/`mut`/
  `slice_mut`/`dyn_mut`/`dyn_own`, and "a shared borrow of an object is Copy" (`test_req_builtin.c:55-95`).
  Nothing in `req_builtin.c` second-guesses it.
- **The host's result mapping** is the plan's Requirement 20 and M3's four values, one for one
  (`sat_host.c:65-94`), including `WHERE_FAILED → SAT_WHERE_FAILED` (the Q185 case must reach M3, and it
  does: `test_req_host.c:129-146`) and `ASSUMED`/`BUILTIN → SAT_MATCH` with the caller's own arguments.
  `out_args` comes from `req_improve` only when improvement actually learned something
  (`sat_host.c:70-77`), which is the right reading of "may bind variables".
- **`query` degrades safely**: an unregistered requirement declaration is `SAT_NOMATCH`
  (`sat_host.c:58-62`), and a freed context forgets its mapping (`sat_host_forget`, `test_req_host.c:190-203`).
  EB-1 is the one hole in that story, and it is in `op`, not `query`.
- **`op` reads the satisfaction's own bindings** by operation index (`sat_host.c:97-117`,
  `req_op_index`), returns NULL for an unbound operation and for a requirement that does not declare it,
  which is what Requirement 26 (the vtable and M6) needs, `test_req_host.c:157-187`.

## Judged not a defect (and why)

These four look like defects at first reading; each was checked against the spec and the design and none is
one. They are recorded so the next reviewer does not re-open them.

1. **`req_builtin` is consulted *before* the satisfaction table** (`dispatch.c:217-224`). For `Copy`,
   `Zeroable`, `Integer` and a plain enum's `PartialEq` this is safe precisely because `coh_add` refuses a
   user satisfaction of them (`coherence.c:173-180`), so no table entry can compete. For `Send`/`Sync` the
   order also looks wrong — an `unsafe satisfy Send(X)` is meant to override a *negative* structural
   answer — but the builtin branch returns only when the hook says **yes**; a "no" falls through to the
   table, so the `unsafe` satisfaction is found. With M5's real table, `Send(MyUnsafeType)` resolves to the
   user's satisfaction as §3 of `spec/concurrency.md` wants. The only difference from an ideal order is
   that when both agree the answer is `RES_BUILTIN` rather than `RES_FOUND`, which matters only if a
   `Send`/`Sync` operation existed to bind (it does not).
2. **The `Send`/`Sync` hook answers yes for every concrete type** (`reqs_reg.c:293-298`). This is the
   documented M5 placeholder ("permissive until M5 installs it", `req_builtin.c:20-22,75-81`), and it
   cannot make a *sound* program wrong in the other direction: it can only accept a non-`Send` type that M5
   will later reject. `ADF_SEND`/`ADF_SYNC` and violation reporting are M5's.
3. **`req_builtin_domain` returns true for `Integer` on any type, including `bool`.** The message ("the
   compiler provides this answer for every type it applies to") is slightly off for a type `Integer` does
   not apply to, but the outcome is right: Q179 says "*and by nothing else*; user code may not write
   `satisfy Integer`", so an E506 rather than a fall-through to the table is the wanted behaviour, and the
   plan (decision R3-2) fixes the code as provisional.
4. **`is_plain_enum` answers `PartialEq` for a generic plain enum** (`enum E(T) { A }`). Q136's "every plain
   enum" and `spec/lib/derive.md`'s "enums order by variant declaration order first" are keyed on the
   *discriminants*, and a generic plain enum's discriminants do not depend on `T`, so the compiler-provided
   answer is right and the `T` payload case (an enum with a payload) is correctly excluded.

## Interface notes for M4b

1. **`gen_env` is a single global slot with no save/restore.** `gen_set_env` writes `GenCtx.curenv`
   (`reqs_reg.c:89-95`), and the documented pattern is "set around a body, NULL outside"
   (`generics.h:69-72`). There is no nesting guard and no helper that restores the previous value, so any
   recursive entry into a body check (a satisfaction's bound function checked while a generic item is being
   checked, for example) silently replaces the environment for the rest of the outer body. A
   `gen_env_save`/`gen_env_restore` pair, or an explicit `Env *` threaded through `TcGenHooks`, would make
   this impossible to get wrong. See EB-2 — the same fix covers both.
2. **`Env`'s fact vector is rebuilt per insertion** (`env.c:47-58` copies on every push), so adding *n*
   facts costs O(n²) arena bytes. Fine for a `where` clause, worth knowing before M4b calls `env_add` in a
   loop over a large import's satisfactions.
3. **Four copies of "the same predicate" and two copies of `host_flags`.** `env.c:22-36` and
   `reqs_reg.c:213-227` are the same function (one compares `ty_erase`, the other `Type.shape` — the same
   thing today); `orphan.c:23-30`'s `host_flags` is repeated inline at `coherence.c:59-63`. Not worth a
   change now; worth collapsing before a third caller appears.
