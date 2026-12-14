# Review A33: M4a coherence, placement, dispatch and improvement

Reviewed: `compiler/src/sema/coherence.c`, `dispatch.c`, `orphan.c`, `sattab.c`, `improve.c`
(plus what they call and what calls them: `reqs_reg.c` `flags_for`/`req_bind_known`, `tyops_unify.c`,
`tyops_match.c`, `diag_req.c`'s E506/E507, `sat_host.c`).

Authorities, in this order: `spec/rules.md` H.2–H.4 (with H.7), `spec/language.md` Q95, Q97, Q138, Q155,
Q139, Q185 and §8.5. The M4 plan's Requirements 6, 8, 9, 12 and 22 are treated as a claim to be checked,
not as an authority; where the plan and the spec disagree the spec wins and the difference is noted.

Tests read alongside the code: `tests/unit/test_req_{sattab,orphan,coherence,dispatch,improve,diag}.c`
and the fixture `tests/unit/gfix.h`. A rule that is implemented without a test, or a test that asserts
something the spec does not say, is reported below.

Gates at review time: `make -C compiler test-unit` 134 PASS / 0 FAIL; `make -C compiler test`
conformance 846 passed / 0 failed, cli 84 / 0, build 13 / 0. No compiler source was changed by this
review; the probes below are throwaway copies of unit tests compiled in `/tmp` against `build/libcomp.a`.

Counts: **1 high, 1 medium-high, 1 medium, 4 low**, plus three interface notes.

---

## CD-1 (high) Dispatch answers a tuple that mentions a type parameter from the environment only, so a generic satisfaction can never apply inside a generic body

**Rule.** `spec/rules.md` H.4 step 2–3: dispatch substitutes the call's arguments, finds the satisfaction
whose tuple *one-way matches* them, then checks that candidate's `where` clause recursively. There is no
environment step in H.4 at all; abstract arguments enter the picture only through the recursion, when a
matched `where` predicate such as `Iterator(I, T)` reaches a leaf that is a type parameter and is answered
as an assumption (`spec/language.md` §9.8, Q99). `spec/generics.md` §1 says the same from the other side:
a generic body may use only the operations of its constraints — that is a rule about *operations on `T`*,
not about tuples such as `Iterator(Vec(T), _)`, which are about `Vec` and hold for every `T` because the
prelude's satisfaction for `Vec` has no `where` clause.

**Code.** `dispatch.c:209-213`:

```c
    /* An abstract tuple is answered by the environment, never by the table. */
    if (any_param(args, n)) {
        out->kind = env_has(g, st->e, r, args, n) ? RES_ASSUMED : RES_NONE;
        return;
    }
```

`any_param` (`dispatch.c:76-86`) tests `TF_HAS_PARAM`, which is inherited by every compound type, so the
short circuit fires for `Iterator(Vec(T), _)`, `PartialEq(Option(T))`, `Deref(Cell(T), _)` — any
tuple that merely *mentions* a parameter. The table is never consulted and the candidate's `where` is
never checked. `RES_NONE` then becomes `SAT_NOMATCH` at `sat_host.c:90-93` and an E505 at the call site.

**Why that differs.** The shortcut is the `where`-checking half of `wf_check` (Requirement 15: "an
abstract argument needs the constraint in the environment"), applied inside dispatch. For a *type
expression* that is right; for a *dispatch question* it is too strong. The correct resolution of
`Iterator(Vec(T), ?I)` is: match the prelude's `satisfy(U: type) Iterator(Vec(U), VecIter(U))`, bind
`U := T`, find no `where` predicates, and answer FOUND with `?I := VecIter(T)`. The code answers "no
satisfaction". The motivation given in the header comment (`dispatch.c:12-16`) — "a headless
`satisfy(U: type) R(U)` would match, and that is exactly the wrong answer" — is a real hazard, but the
correct guard for it is the recursion, not a blanket refusal: a blanket satisfaction with a `where` still
has to justify itself from the environment, and a blanket satisfaction *without* a `where` genuinely does
hold for every `U` (its legality is coherence's business, H.2, not dispatch's).

**Consequence.** Ordinary generic code is rejected with E505:
`fn count(T: type, v: ref(Vec(T))) -> u64 { for e in v { ... } }` — §8.5 first asks `Iterator(ref(a, Vec(T)), ?I)`,
the prelude's `Vec` satisfaction applies for every `T`, and this code says E505. Likewise
`if a == b` on two `Option(T)` values, and the whole of the plan's `spec/examples/map.sc` target in
generic helper functions.

**Repro** (`tests/unit/test_req_coherence.c`-style fixture; verified in `/tmp/m4aprobe/p1.c`):

```c
/* satisfy(T: type) R(Vec(T))   with no `where` */
gd = fx_sat_decl(&fx, u, 1); tp = fx_param(&fx, gd, 0);
coh_add(fx.g, fx_sat_rec(&fx, gd, r, u, (const Type *[]){ fx_ty(&fx, vec, tp) }, 1, NULL, 0));
/* ask R(Vec(U)) where U is another declaration's parameter */
res = req_resolve(fx.g, NULL, r, (const Type *[]){ fx_ty(&fx, vec, T) }, 1, RM_STRICT);
/* observed: RES_NONE (3).  Expected per H.4: RES_FOUND.                */
/* the same query with Vec(i32) is RES_FOUND (0), which hides the bug. */
```

**Test that hides it.** `test_req_dispatch.c:132-164` (`abstract_tuple`) covers exactly the hazard — a
headless blanket `satisfy(U) Peq(U)` must not answer `Peq(T)` — and nothing else. There is no test where
a *generic but non-blanket* satisfaction should apply to a partially abstract tuple, which is the case
that breaks. The same gap lets `test_req_dispatch.c:188-196` pass: it queries `Iterator(Vec(i32), ?T)`
with a *concrete* first argument.

**Fix direction.** Drop the `any_param` short circuit and let the match + `where` recursion run; add the
environment answer where it belongs — as the fallback for a *leaf* predicate whose arguments are
parameters, which `req_builtin`/`env_has` already does for `Copy`/`Zeroable`/`Integer`
(`dispatch.c:210-213` would become the last resort, not the first). Then a blanket `satisfy(U) R(U)`
answers `R(T)` whenever its `where` holds — and `where R(T)` holds only from the environment.

---

## CD-2 (medium-high) `Deref` and `DerefMut` are not `RQ_UNIT_ONLY`, so the placement rule of H.2/Q155 is unenforced and the test that claims to cover it passes for the wrong reason

**Rule.** `spec/rules.md` H.2: "`Deref(T, U)` and `DerefMut(T, U)` … A type may satisfy them **only in its
own unit** (H.3, place 2, user smart pointers included); the prelude does not satisfy them for `own(T)` or
`gc(T)`". `spec/language.md` Q155: "satisfiable in the type's unit". Plan Requirement 6 additionally asks
for "with the declared type itself as first argument" (so `satisfy Deref(ref(a, Point), i32)` is E507).

**Code.** `reqs_reg.c:42-63` `flags_for`:

```c
    case PR_ITERATOR: case PR_INTO_ITER:
    case PR_DEREF: case PR_DEREF_MUT:
    case PR_AS_SLICE: case PR_AS_SLICE_MUT:
        return RQ_DETERMINING;            /* no RQ_UNIT_ONLY */
```

`orphan_place` (`orphan.c:83-92`) applies the "declared type itself, in its own unit" test only under
`RQ_UNIT_ONLY`, so for `Deref`/`DerefMut` placement falls through to the ordinary two-place rule
(`orphan.c:94-107`) and place 1 (the requirement's unit — the prelude, since `Deref` is a prelude
requirement) is accepted for *any* type.

**Why that differs.** H.2 removes `Deref`/`DerefMut` from the place-1 half of H.3. The syntax that this
allows is what H.2 explicitly wants to prevent: `satisfy Deref(ref(a, Vec(T)), U)` in `Vec`'s unit is
accepted, although the declared type is not the first argument, so a type can end up with two ways to
deref. The code's own documentation asserts the opposite of what it does: `orphan.c:16-19` ("`Drop`,
`Deref`, `DerefMut`, `Send` and `Sync` (`RQ_UNIT_ONLY`)"), `reqs.h:24` ("`RQ_UNIT_ONLY /* Drop Deref
DerefMut Send Sync` …") and `test_req_orphan.c:17-19`.

**Repro** (verified in `/tmp/m4aprobe/p5.c`):

```c
rderef = fx_prelude_req(&fx, PR_DEREF, 2);
printf("flags=%u\n", req_get(fx.g, rderef)->flags);   /* 9 = DETERMINING|PRELUDE; want 13 */

/* 1. the prelude satisfies Deref for another unit's type -> accepted (0) */
coh_add(… sat in f->prelude_unit, args {Vec(T), T} …);
/* 2. a wrapper first argument in Vec's own unit -> accepted (0) */
coh_add(… sat in std/ov, args {ref(a, Vec(T)), T} …);
```

Both must be E507 (1). Note also that `spec/generics.md` §4's "the prelude does not satisfy them for
`own(T)` or `gc(T)`" is currently unenforceable: a prelude satisfaction of `Deref(own(T), T)` is accepted.

**Test that hides it.** `test_req_orphan.c:231-238` (`unit_only`) says "Deref(Point, i32) is Point's own
business: legal in user.sc, E507 in Vec's unit" — and both assertions hold with *or* without the
`RQ_UNIT_ONLY` rule, because they are decided by place 2 alone. The test therefore proves nothing about the
rule it names; the two cases that distinguish it (the probe above) are untested. A test that would catch
the defect: `satisfy Deref(Point, i32)` written *in the prelude unit* must be E507, and
`satisfy Deref(ref(a, Point), i32)` in `user.sc` must be E507.

**Fix direction.** `PR_DEREF`/`PR_DEREF_MUT` → `RQ_DETERMINING | RQ_UNIT_ONLY`. (This also makes
`diag_req.c:214-232` reachable for `Deref`, see CD-5.)

---

## CD-3 (medium) Coherence treats a neutral term and a closed term as disjoint, so a possible overlap is assumed away

**Rule.** `spec/rules.md` H.2: "A value argument (`[N]T`, `const n: u64`) unifies with a parameter, and
with another closed term when the two are equal under G.5.2; two neutral terms that are not identical are
treated as unifying, **so a possible overlap is reported rather than assumed away**." The stated principle
is conservative: report when an overlap is possible.

**Code.** `tyops_unify.c:185-204` `unify_term` returns `false` as soon as the two kinds differ:

```c
    if (a->k != b->k)
        return false;                 /* CONST_NEUTRAL vs CONST_VAL lands here */
```

So `satisfy(const n: u64) R(Arr(n + 1))` and `satisfy R(Arr(3))` do not overlap, although they overlap
when `n = 2`. Two distinct neutrals *do* unify (the `CONST_NEUTRAL` case sets `neutral_seen`), so the
code is stricter exactly where the argument is "could be equal" rather than "are equal".

**Why that differs.** H.2's sentence covers the case where a normal form is not known: with a free
parameter in the term the two *can* be equal, so the overlap must be reported. The same silence appears
one level up in dispatch: `ty_match` requires `CONST_NEUTRAL` patterns to match only themselves, so
`R(Arr(3))` does not dispatch to `satisfy(const n: u64) R(Arr(n + 1))` either. G.5.3/decision 2 say a
neutral term where equality is needed is an *error that asks for a fact*; silently answering "no
satisfaction" and "no overlap" is neither the conservative nor the rejecting answer.

**Repro** (verified in `/tmp/m4aprobe/p4.c`; `arr_of` builds `Arr(term)`):

```c
a = R(Arr(neutral(0x1111)));   b = R(Arr(val(3)));   c = R(Arr(neutral(0x2222)));
sat_overlap(a, b) -> 0     /* want 1: they agree when the neutral is 2 */
sat_overlap(a, c) -> 1     /* correct: two neutrals are assumed to unify */
```

**Test that hides it.** The plan's A26 row asks `test_req_coherence.c` for a "`[N]T` neutral" case; there
is none (`cterm_neutral` appears only in `test_gen_unify.c:173` and `test_gen_match.c:150`, both of which
test the *unifier* and the *matcher*, not `sat_overlap`). A test in `test_req_coherence.c` with the pair
above would catch it.

**Side note (same finding).** `coherence.c:130` calls `unif_neutral_seen(u)` and throws the answer away,
so the E506 text says "overlap on (…)" with the same certainty when the overlap was *assumed*. H.7 asks
for the two satisfactions and the unified tuple; either say "possible overlap" or do not compute the flag.

---

## CD-4 (low) `RM_QUERY` turns a cycle into "not satisfied", but Q185's exception is only about a failed `where` clause

**Rule.** `spec/rules.md` H.4 step 3 sends two distinct failures in two directions: "a match whose `where`
clause fails counts there as not satisfied and falls through to `IntoIter`" (the one exception,
`spec/language.md` §8.5, Q185), and "a resolution that reaches the same requirement and arguments again
while checking its own `where` clauses is a cycle and is E505, which names the cycle". Q185 repeats the
exception as "a match whose `where` fails".

**Code.** `dispatch.c:158-166` folds `RES_NONE` **and** `RES_WHERE_FAILED` to `RES_NONE` in query mode, but
leaves `RES_CYCLE`/`RES_STUCK` to fall into the `else` branch at `dispatch.c:171-174`. The cycle therefore
survives to the top of the query as `RES_CYCLE`, and `sat_host.c:90-93` maps `RES_CYCLE` and `RES_NONE`
both to `SAT_NOMATCH`. Net effect: an `Iterator` query that runs into a cyclic `where` chain is answered
"not satisfied", the `for` falls through to `IntoIter`, and the cycle is never reported.

**Why that differs, and how much it matters.** Q185's exception is scoped to a failed `where`, and it is
scoped to the `Iterator` test; a cycle is an error wherever it is found (H.4 step 3, H.2 "no negative
reasoning"). The damage is a wrong diagnostic or, when `IntoIter` happens to match, a silently accepted
program: `for x in it` either reports E505 about `IntoIter` instead of E505 about the cycle, or compiles the
loop and never mentions the cyclic `Iterator` satisfaction at all. The deeper cause is EB-3 in the A34
review: `SatResult` has no value for a cycle, so the host *cannot* report one; only `req_resolve` +
`diag_unsat` can.

**Repro.** `test_req_dispatch.c:94-128` (`cycle`) already builds the chain; add

```c
res = req_resolve(fx.g, NULL, w.rpeq, …, RM_QUERY);   /* observed RES_CYCLE, then SAT_NOMATCH */
```

**Judged not a defect:** folding *nested* `RES_NONE` in query mode (a predicate with no satisfaction at
all) is right — Q185's "a match whose `where` fails" covers a clause that fails because one of its own
predicates is unsatisfied — and it is what the stage note decided.

---

## CD-5 (low) The E507 for the `RQ_UNIT_ONLY` rule names an empty type in exactly the spec's own example

**Rule.** `spec/rules.md` H.3: "`satisfy Drop(ref(a, Vec(T)))` and `unsafe satisfy Send(own(Vec(T)))` are
E507 everywhere"; H.7: a failure of C1/D1 is reported with the satisfactions and their units.

**Code.** `diag_req.c:214-232` builds the message from `s->args[0]->decl`:

```c
        if (s->nargs && s->args[0] && g->host.decl_name)
            decl = tyctx_sym_str(g->tc, g->host.decl_name(g->host.ud, s->args[0]->decl));
        id = diag_add(…, "a satisfaction of %s may only be written in the unit that declares "
                      "`%s`, with the declared type itself as the first argument", what, decl);
```

When the first argument is a wrapper — the case this diagnostic exists for — `Type.decl` is NULL,
`tyctx_sym_str(tc, 0)` returns `""` (`types.c:217-221`), and the message reads:

```
error: E507: a satisfaction of Drop(ref(_, Vec(T0))) may only be written in the unit that declares ``, with the declared type itself as the first argument
```

**Why that differs.** The user is told that the declared type is the empty string, and the note that
should say where the type lives is skipped (the guard at `diag_req.c:225-228` requires `decl_unit` of
`args[0]->decl`, which is also NULL for a wrapper). The right name is the *head* of the first argument
(`orphan_head`, which the general branch at `diag_req.c:242-255` already uses), and H.3 wants the unit.

**Repro** (verified in `/tmp/m4aprobe/p3.c`): `coh_add` of `satisfy(T) Drop(ref(a, Vec(T)))` in `Vec`'s
unit prints the message above.

**Test that hides it.** `test_req_diag.c:172-204` (`e507`) is a golden-text test of the *general* branch
only; the `RQ_UNIT_ONLY` branch has no golden test — which is also why CD-2 was not noticed by the A32 pass.

---

## CD-6 (low) Three different magic depth limits decide when a `where` chain stops answering

**Rule.** Nothing in the spec allows a chain length to change an answer. Requirement 12 wants a cycle
(E505 naming the cycle) and H.4 wants "no candidate" and "the candidate's `where` failed" to be the only
two failures; a resolution that is merely deep is none of those.

**Code.** `dispatch.c:29` `DISPATCH_MAX_DEPTH 32` → `resolve_in` returns `RES_NONE` at
`dispatch.c:280-283`, which a caller reads as "no satisfaction" (E505) rather than as an internal limit;
`reqs_reg.c:248` `closure_walk` stops at `depth > 16`, silently dropping prerequisite facts from the
environment; `improve.c:26,53` `IMPROVE_MAX_DEPTH 8` makes improvement silently give up, so a `for` then
needs an annotation. The three limits apply to the same chain (satisfaction `where`s are prerequisites and
are what improvement walks), so a program can be accepted at depth 8, wrong at 17 and "unsatisfied" at 33.

**Repro.** Build a chain of 33 satisfactions `R0(X) where R1(X) … where R33(X)` in the fixture and resolve
`R0(i32)`: observed `RES_NONE`. With `closure_walk`'s 16, `env_has` loses the predicate at distance 17
(`test_req_env.c:50-95` builds a chain of 3).

**Judged not a defect (partly):** a bound is needed (a malformed table must not hang), but the failure
should be distinguishable — an internal diagnostic or a "chain too deep" E505 that says so — and the three
numbers should be one constant with one comment, since they are the same recursion depth.

---

## CD-7 (low) Two matching satisfactions are resolved to the first silently; dispatch has no "two candidates" guard

**Rule.** `spec/rules.md` H.4 step 2 assumes uniqueness ("by the no-overlap rule of H.2, at most one
candidate matches"), and H.2 makes a second one E506. Requirement 12 states the same assumption.

**Code.** `dispatch.c:229-251` counts `hits` and keeps the first match:

```c
        if (hits == 0) { found = s; match = m; }
        hits++;
    }
    if (!found) { out->kind = RES_NONE; return; }
```

`hits` is then unused. If per-unit coherence ever misses a pair — for example through CD-3, through
imported interfaces that were never checked together (`coh_check_all` is M8's link step), or through a
table built by a test — dispatch silently picks whichever satisfaction was inserted first, i.e. the chosen
implementation depends on load order. Requirement 12's phrase "no fallback" is about *not* trying a second
candidate; here a second candidate is not the fallback but an undetected coherence error.

**Repro.** `test_req_improve.c:153-188` (`two_candidates`) inserts two satisfactions that both match and
bypasses `coh_add`; the same two satisfactions through `req_resolve` return `RES_FOUND` on the first one
with no diagnostic.

**Fix direction.** `hits > 1` should be `RES_NONE` plus an internal "overlap escaped coherence" error, or
a distinct `ResKind`, rather than a silent choice. `improve.c:82` already refuses to improve when
`hits != 1`; only dispatch ignores it.

---

## Checked and found conforming

These are the places where the three sources agree and the code matches; each was read against the spec
text, not against the comment.

- **`RES_STUCK` is about the determining prefix** (`dispatch.c:64-74`, `203-206`): `any_unknown` tests only
  the first `ndet` arguments and `ndet` is `req->ndet ? req->ndet : 1` for a determining requirement, 0
  (=all) otherwise. `test_req_dispatch.c:182-196` pins the intended case. Correct per Requirement 20 and
  the stage decision.
- **`ndet` is 1 for every determining requirement** (`reqs_reg.c:175-176`): right for `Iterator(I, T)`,
  `IntoIter(C, I)`, `Deref(T, U)`, `DerefMut(T, U)`, `AsSlice(T, E)`, `AsSliceMut(T, E)`, which is the
  whole list of H.2, and a user requirement cannot acquire the flag (only `req_bind_known` sets it, from a
  prelude name). `AsStr` is correctly *not* determining.
- **A union is not an orphan head** (`orphan.c:62-71`: `flags & (ADF_STRUCT | ADF_ENUM)`), which is what
  H.3 and Q138 say ("the first declared `struct` or `enum`"), and what `test_req_orphan.c:140` asserts. The
  plan's Requirement 6 lists `union`; the code and the tests are right and the plan is wrong. This leaves
  a *spec* question, not a code defect: a generic union (generics.md §3) can never be the head of its own
  satisfaction, so `satisfy Show(MyUnion)` is legal only in the requirement's unit. Worth an entry in
  `compiler/docs/spec-issues.md` rather than a code change.
- **The wrapper list of Q138 is exactly the code's** (`orphan.c:47-59` and `sattab.c:80-95`): `ref`, `mut`,
  `own`, `gc`, `[]T`, `slice_mut(a, T)`, `[N]T`, one deterministic walk; `ptr`, tuple, function, closure,
  `dyn_*`, `str`, primitive and parameter reach no head.
- **Bucketing is a sound *lookup* device.** `bucket_of` peels the same wrappers, so two argument tuples
  that unify always land in the same bucket or in WILD, and `sattab_candidates` always appends WILD
  (`sattab.c:186-216`). Verified case by case for `ref(a, U)`, `[]U`, `[n]U`, `Vec(U)`, `ptr(T)`, `str`,
  primitives and 0-argument requirements; a coarse bucket (all `ptr` pointees share a tag) only adds
  candidates that `ty_match` rejects, which is what `test_req_sattab.c:98-126` shows.
- **Coherence's candidate scan is conservative in the right direction** (`coherence.c:32-64, 188-196`): a
  new satisfaction whose first argument has no head (parameter, tuple, `ptr`, `str`, primitive) scans
  *every* bucket of the requirement, not just WILD; one with a head scans its bucket plus WILD. So no
  overlapping pair can hide in an unvisited bucket.
- **A wrapped and an unwrapped form never unify** (different outer constructors, `tyops_unify.c`), and two
  satisfactions whose first arguments unify are E506 for a determining requirement whatever the rest are
  (`coherence.c:105-119`), which is H.2's "checked on the first argument alone".
- **`where` clauses are ignored and lifetimes are erased** in the overlap test (`unify_type` compares
  `shape`, which elides every region), including the `ref(a, T)` vs `ref(b, T)` case
  (`test_req_coherence.c:127-140`).
- **E506/E507 codes and shape** match H.2/H.3/H.7 (`diag_req.c`), including "names both satisfactions,
  their units and the unified tuple" and the `AsSlice`/`AsStr` "range-index view satisfied twice" pair.
- **`coh_check_all` is a link-time re-check** in the sense H.3 asks for: every pair per requirement by
  unification, plus the Q139 cross-requirement pair, no re-check of placement (`coherence.c:216-259`).
- **Improvement is recursive through the `where` chain** (`improve.c:112-143`) and answers "learned
  something" rather than "found a candidate" (`improve.c:147-163`), which is what makes
  `for x in ^v` reach `IntoIter` → `Iterator(mut(a, I), T)` → `Iterator(Vec(T), T)`.
- **`RM_QUERY` is used for the `Iterator` test only**, and `req_resolve`'s default is `RM_STRICT`
  (`sat_host.c:64`, `req_holds` at `dispatch.c:311-315`), so the exception cannot leak to another query.

## Interface notes (not defects, worth carrying into M4b)

1. **Three of the six `RQ_*` flags have no reader.** `RQ_COMPILER_ONLY`, `RQ_PRELUDE` and `RQ_UNSAFE_OK`
   are set by `req_bind_known` and read nowhere (`RQ_DETERMINING`, `RQ_UNIT_ONLY` and `RQ_STRUCTURAL` are
   read). `reqs.h:21-28` documents them as if consumed. In particular G.4.0 ("a prelude requirement is
   satisfied for primitives only in the prelude") has no code at all: it falls out of a primitive having
   no head, which is correct but incidental. M4b must not build a check on `RQ_PRELUDE`.
2. **`improve.c:119` follows only a `where` predicate of the *same* requirement** (`p->req != r →
   continue`) and assumes the two tuples have the same positions (`tmp[j] = args[j]`). That covers the
   spec's chain (`Iterator` → `Iterator`, Q185) but not a chain that hops between requirements, which
   Requirement 22's wording ("`IntoIter` then `Iterator`") can be read to allow. The §8.5 loop's
   IntoIter→Iterator hop does not need it (the prelude's `IntoIter` satisfaction has no `where`), so this
   is a limitation to state, not a bug to fix now.
3. **`Sat.imported` is declared and never written** (`reqs.h:66`); per-unit checks against imported
   satisfactions will need it, and `coh_add` currently cannot tell an imported satisfaction from a local
   one (it does not need to, but E506's note text will).

## Test coverage gaps in the A24/A26/A27/A30 files

Straight from the plan's own A rows, still absent after the review:

- A26 asks for a "`[N]T` neutral" coherence case; absent (see CD-3).
- A26 asks for E507 cases for the two-place rule; `test_req_orphan.c` has them, but the `RQ_UNIT_ONLY`
  branch of `orphan_place` is only exercised through `Drop`, never through `Deref`/`DerefMut`/`Send`
  (CD-2), and its *diagnostic* is never rendered (CD-5).
- No test asks a dispatch question about a tuple that merely mentions a type parameter while a *generic
  (non-blanket)* satisfaction should apply (CD-1); `abstract_tuple` only pins the blanket hazard.
- No test drives two matching candidates through `req_resolve` (CD-7).
- `test_req_dispatch.c` has no case where a nested `where` predicate is itself `RES_STUCK`, nor where a
  `where` chain exceeds the depth limits (CD-6).
