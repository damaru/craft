# std/induct: library proof patterns and induction principles

Date: 2026-12-05
Status: Specified-anchor (the module and its role are fixed by `spec/rules.md` §I and §G.3; the concrete signatures below are **(new)** where marked)
Tier: compile-time (`spec/stdlib.md` §5; Step 7 proof checking only, zero run-time cost)
Anchor: `spec/rules.md` §I.1 to §I.5 (library rule patterns), §G.3 (Q-P3, option C), §C.2 (`rewrite_at`, `sym`, `trans`, `cong` named as library lemmas; `and_intro`, `and_elim_l`, `and_elim_r`, Q178), §C.4 (structural termination check)
Depends on: none (the prelude proof language: `prop`, `eq`, `holds`, `refl`, `rewrite`, `absurd`, `exists`, `forall`)
Replaces: none (there is no C99 counterpart; the nearest ancestor is the induction principles of Bend's `LAWS.bend`, `spec/rules.md` Annex S)

## 1. Purpose and scope

`std/induct` is a library of proof defs. A user proof that needs symmetry or transitivity of `eq`, congruence under a function, rewriting of selected occurrences, or induction over an unsigned integer, a slice or a tagged union applies a pattern from this module instead of re-proving it (`spec/rules.md` §I.1). Each pattern is a `pub law` with a same-named `pub comptime fn` proof def in one unit (`rules.md` §B.2, §C.1), takes a *motive* (a proposition-valued function) where the statement is general, and is checked once, when this unit is compiled; a user proof checks only the application: the motive, the arguments and the result type (`rules.md` §I.3).

It does not: add proof terms or rules to the checker (the core stays `refl`, `rewrite`, `absurd`, application, `lemma(args)`, `match`/`if` refinement, `todo`; `rules.md` §C.2); prove arithmetic identities (`rules.md` §G.2, §B.9: those are prelude entries); define tactics or automation; contain any run-time code.

Decided anchor facts restated here: induction principles are library functions, each proved by recursive proof defs under the structural check of C.4 (`rules.md` §G.3, option C); a pattern that relies on a prelude law lists it in its own assumption set (`rules.md` §I.4); patterns are specialised only by applying them, never by re-proving (`rules.md` §I.5).

## 2. Import

```
use induct = include(std/induct.sc);
```

`include(std/induct.sc)` imports the unit's `pub` laws and proof defs with their statuses, without copying text and without re-checking them in the importing unit (`rules.md` §I.2, `language.md` §2.1). The search order is that of `language.md` §3.3 (Q2). The file name `std/induct.sc` is **(new)**: `rules.md` §I.2 left the path "to be decided with the module rules"; this follows the `std/<name>.sc` convention of `spec/lib/README.md`. After `use induct = ...` the qualified names `induct.sym`, `induct.induct_u32`, and so on are in scope; with the unqualified form `include(std/induct.sc);` the names `sym`, `trans`, `cong` are brought in and may clash (E203).

A proof def is not a runtime function: its name may be shared with its law only, never with a runtime function in the same scope (`language.md` §3.1, E210).

## 3. Types

None. The module declares no type. Motives have the function type `(T) -> prop` of `language.md` §4.6 with `prop` as result (`rules.md` §B.1, §F.2 #6, G.3 option B). A motive is a compile-time value: a function literal `(x) => P(x)` inside a proof, or a `comptime fn` that returns `prop`. It is checked, never run, and never lowered (`rules.md` §C.1).

## 4. Requirements

None declared and none satisfied. The unit relies on the prelude requirements only through the types it mentions (`Option`, `Result`).

## 5. Functions and methods

All items are `pub`. Each is shown as its law line; the proof def has the same name and the same signature (`rules.md` §C.1) and is given in the bullet after it. Hypothesis parameters follow value parameters and may mention only value parameters listed before them (`rules.md` §B.2). Compile-time parameters (`T: type`) come first (`grammar.md` §2.3). All laws are discharged `by proof`.

**Notation (new).** The step hypotheses of the induction principles are universally quantified propositions. They are written with the proposition constructor `forall(x: T, P(x))`, the dual of `exists(x: T, P(x))` (`rules.md` §B.1, §G.4.7): `step(v)` instantiates the quantifier at the value `v` and yields `P(v)`, and a proof of an implication is applied as in `rules.md` §C.2 (`p(h1, h2)` is `p(h1)(h2)`). `forall` has core introduction and elimination rules (`rules.md` §C.2, Q151, L-induct-1), so the laws here are plain `proved`.

### 5.1 Equality lemmas

```
pub law sym(T: type, a: T, b: T, h: eq(T, a, b)) -> eq(T, b, a) by proof;
pub law trans(T: type, a: T, b: T, c: T, h1: eq(T, a, b), h2: eq(T, b, c)) -> eq(T, a, c) by proof;
pub law cong(T: type, U: type, f: (T) -> U, a: T, b: T, h: eq(T, a, b)) -> eq(U, f(a), f(b)) by proof;
pub law rewrite_at(T: type, motive: (T) -> prop, a: T, b: T, h: eq(T, a, b), p: motive(a)) -> motive(b) by proof;
```

- `sym`: from `a == b` conclude `b == a`. Proof: `return rewrite(h, refl());`. The goal `eq(T, b, a)` rewrites `a` to `b` and becomes `eq(T, b, b)`.
- `trans`: from `a == b` and `b == c` conclude `a == c`. Proof: `return rewrite(sym(T, b, c, h2), h1);`. The goal `eq(T, a, c)` rewrites `c` to `b`, becomes `eq(T, a, b)`, and `h1` has that type.
- `cong`: equal arguments give equal results of any function value `f`, which stays a neutral term (`rules.md` §C.3). Proof: `return rewrite(h, refl());`.
- `rewrite_at`: rewrite exactly the occurrences that the motive abstracts. `motive(x)` marks the positions of `x` that change. Proof: `return rewrite(sym(T, a, b, h), p);`. Surface `rewrite(h, p)` rewrites every occurrence of `nf(a)` in the goal (`rules.md` §C.2); the motive restricts it. It is provable from surface `rewrite` because `motive` is an opaque parameter here (`rules.md` §C.2, last paragraph); at an application `motive` is a concrete function, and the checker checks the application: it normalises `motive(a)` and `motive(b)` and compares the result type (`rules.md` §I.3).

Effects: none at run time. Errors: an application whose `h`, `p` or motive does not have the stated type is E500 at the call, naming the law (`rules.md` §D.2, §C.6).

**Conjunction lemmas (new, Q178).** The proofs that `std/derive` generates for `Eq` (`derive.md` §5.2) glue the field laws with `&&` over `holds`, and nothing in `rules.md` stated them, so they are library lemmas, proved from the core (no prelude entry, plain `proved`):

```
pub law and_intro(a: bool, b: bool, ha: holds(a), hb: holds(b)) -> holds(a && b) by proof;
pub law and_elim_l(a: bool, b: bool, h: holds(a && b)) -> holds(a) by proof;
pub law and_elim_r(a: bool, b: bool, h: holds(a && b)) -> holds(b) by proof;
```

- `and_intro`: `return rewrite(ha, rewrite(hb, refl()));`. The goal `eq(bool, a && b, true)` rewrites `a` to `true`, becomes `eq(bool, b, true)` after normalisation, then `hb` rewrites `b` to `true` and `refl()` closes it.
- `and_elim_l`: `if a { return refl(); } else { return absurd(h); }`. In the `else` case the fact `a == false` makes `a && b` normalise to `false`, so `h` is `eq(bool, false, true)`, which `absurd` refutes.
- `and_elim_r`: `if a { return h; } else { return absurd(h); }`; with the fact `a == true`, `h` normalises to the goal.

### 5.2 Induction over unsigned integers

One principle per unsigned width: `induct_u8`, `induct_u16`, `induct_u32`, `induct_u64`, `induct_usize`. (A single `T`-generic form would need a requirement for "unsigned integer type" that the prelude does not declare; `usize` has the target width, `language.md` Q69.) Shown for `u32`:

```
pub law induct_u32(motive: (u32) -> prop, n: u32,
                   base: motive(0),
                   step: forall(k: u32, (holds(k != 0), motive(k - 1)) -> motive(k))) -> motive(n) by proof;

comptime fn induct_u32(motive: (u32) -> prop, n: u32, base: motive(0),
               step: forall(k: u32, (holds(k != 0), motive(k - 1)) -> motive(k))) -> motive(n) {
    match n {
        0 => { return base; }
        default => { return step(n)(refl(), induct_u32(motive, n - 1, base, step)); }
    }
}
```

- Meaning: if `motive(0)` holds and, for every nonzero `k`, `motive(k - 1)` implies `motive(k)`, then `motive(n)` holds for every `n`.
- **Why the predecessor form (new).** The textbook step `motive(k) -> motive(k + 1)` is not used. On a wrapping type it would force the user to prove the wrap case `motive(MAX) -> motive(0)`, and its own proof would need `n - 1 + 1 == n`, an arithmetic identity that the core does not prove (`rules.md` §B.9, §G.2) and so a prelude entry in every user's assumption set. The predecessor form needs neither: in the `default` arm the fact (`n == 0`, false) makes `n != 0` reduce to `true`, so `refl()` proves `holds(n != 0)` (`rules.md` §C.3, case refinement), and `n - 1` is *smaller* by the first row of `rules.md` §C.4. The assumption set of every principle in this module is empty: each is `proved`.
- Termination: the recursive call passes `motive` unchanged and `n - 1` under the fact (`n == 0`, false) with `n` unsigned; hypothesis arguments are not compared (`rules.md` §C.4).
- `step(n)(refl(), ih)`: the first proof argument proves `holds(n != 0)`, the second is the induction hypothesis, the recursive call, of type `motive(n - 1)`.

### 5.3 Induction over slices

```
pub law induct_slice(T: type, motive: ([]T) -> prop, s: []T,
                     base: forall(e: []T, (holds(e.len == 0)) -> motive(e)),
                     step: forall(t: []T, (holds(t.len != 0), motive(t[1..])) -> motive(t))) -> motive(s) by proof;

comptime fn induct_slice(T: type, motive: ([]T) -> prop, s: []T, base: ..., step: ...) -> motive(s) {
    if s.len == 0 {
        return base(s)(refl());
    } else {
        return step(s)(refl(), induct_slice(T, motive, s[1..], base, step));
    }
}
```

(`...` repeats the law's hypothesis types.) Induction on the length, peeling the head: `s[1..]` is smaller by `rules.md` §C.4 (`s[k..]` for a literal `k >= 1` under a fact giving `s.len >= k`; here (`s.len == 0`, false) with `k = 1`). `T` is abstract and unconstrained, as in any proof. A slice in a proof is read-only value data (`rules.md` §C.5), so `str` and `[N]T` are handled by viewing them as slices; `[]T` here is `slice(_, T)`.

### 5.4 Tagged unions

Tagged unions (`language.md` §4.3b) have no single generic principle: its shape depends on the variants of the type. The prelude unions have these case-analysis principles (**new**); they have no induction hypothesis because `Option` and `Result` are not recursive:

```
pub law cases_option(T: type, motive: (Option(T)) -> prop, o: Option(T),
                     h_none: motive(None),
                     h_some: forall(x: T, motive(Some(x)))) -> motive(o) by proof;
pub law cases_result(T: type, E: type, motive: (Result(T, E)) -> prop, r: Result(T, E),
                     h_ok: forall(x: T, motive(Ok(x))),
                     h_err: forall(e: E, motive(Err(e)))) -> motive(r) by proof;
```

Proofs: `match o { None => { return h_none; } Some(x) => { return h_some(x); } }` and the two-arm `match r` likewise. For a user tagged union that is recursive (the payload is a shared borrow of the same type, since `own`, `gc` and `ptr` are outside proofs, `rules.md` §C.5), the user writes the recursive proof def directly: a payload variable `v` bound in an arm `match x { Tag(v) => ... }` is strictly smaller than `x` (`rules.md` §C.4, F.2 #9), which is the induction hypothesis. A generated per-type principle is deferred, see L-induct-3.

## 6. Errors

`std/induct` declares no error type (a proof has no run-time error). Diagnostics from its use, all from `language.md` §15.2:

| Code | Raised when |
|---|---|
| E500 | an application of a pattern is not accepted: motive, argument or result type does not check (`rules.md` §I.3) |
| E503 | the motive or an argument mentions data a proof may not depend on (`own`, `gc`, `ptr`, `union`, floats, `unsafe` code; `rules.md` §C.5) |
| E504 | a recursive proof def fails the structural check (a defect of this library, or of a user proof that recurses itself) |
| E200, E404 | `include(std/induct.sc)` does not resolve, or its interface is missing or stale |
| E203 | an unqualified import clashes on `sym`, `trans` or `cong` |

An application that leaves a law `open` (a `todo()` inside an argument) reports `open`, below every gate level (`rules.md` §C.6, §G.4.5).

## 7. Safety

No `unsafe`, no `unsafe satisfy`. The module adds nothing to the trusted base: each pattern is proved by the checker of `rules.md` §D and re-checked by `judge` from the core file (`rules.md` §D.3), and no pattern here relies on a prelude law (§5.2), so each reports `proved` with an empty assumption set (`rules.md` §C.6, §I.4). A future pattern that does rely on a prelude entry must list it in its own assumption set, which a user sees in their report.

## 8. C lowering and platform

None. The unit contains only `pub law` items and `comptime fn` proof defs, which are checked and never run or lowered (`rules.md` §C.1; `language.md` §3.1). Compiling it writes the interface (`.sci`) with the checked proof bodies and statuses (`language.md` §2.1); it emits no run-time code and no C definitions. An implementation may omit the `.c` file, or emit a placeholder declaration so the file is a non-empty C99 translation unit. Nothing is linked. Behaviour on a freestanding target is the same as on a hosted one. The proofs do not depend on the target, except through `usize` (width of `usize` is the target's and is recorded in the core file, `rules.md` §C.3), which affects only `induct_usize`.

## 9. Examples

Symmetry, then transitivity, in a user proof:

```
use induct = include(std/induct.sc);

law eq_chain(a: u32, b: u32, c: u32, h1: eq(u32, a, b), h2: eq(u32, c, b)) -> eq(u32, a, c) by proof;
comptime fn eq_chain(a: u32, b: u32, c: u32, h1: eq(u32, a, b), h2: eq(u32, c, b)) -> eq(u32, a, c) {
    return induct.trans(u32, a, b, c, h1, induct.sym(u32, c, b, h2));
}
```

Rewriting only the first occurrence, where `rewrite(h, p)` would change both:

```
law one_side(a: u32, c: u32, r: u32, h: eq(u32, g(a), c), p: eq(u32, g(a) + g(a), r)) -> eq(u32, c + g(a), r) by proof;
comptime fn one_side(a: u32, c: u32, r: u32, h: eq(u32, g(a), c), p: eq(u32, g(a) + g(a), r)) -> eq(u32, c + g(a), r) {
    return induct.rewrite_at(u32, (x) => eq(u32, x + g(a), r), g(a), c, h, p);
}
```

Induction by application (the step is the law's own hypothesis):

```
law zero_chain(f: (u32) -> u32, n: u32,
               h0: eq(u32, f(0), 0),
               hs: forall(k: u32, (holds(k != 0), eq(u32, f(k - 1), 0)) -> eq(u32, f(k), 0))) -> eq(u32, f(n), 0) by proof;
comptime fn zero_chain(f: (u32) -> u32, n: u32, h0: eq(u32, f(0), 0),
               hs: forall(k: u32, (holds(k != 0), eq(u32, f(k - 1), 0)) -> eq(u32, f(k), 0))) -> eq(u32, f(n), 0) {
    return induct.induct_u32((k) => eq(u32, f(k), 0), n, h0, hs);
}
```

For a function defined by recursion on `n` (such as `count_down`, `rules.md` §C.4), the direct recursive proof def is shorter, because its `default` arm carries the fact that unfolds the call; a motive-based step cannot unfold `count_down(k)`, since hypotheses are not facts (`rules.md` §B.2, last bullet). The principles are for statements about abstract functions and predicates.

## 10. Open questions

- **L-induct-1: type of the step hypotheses.** **Resolved (Q151):** `forall(x: T, P(x))` is a core dependent function type with introduction `(x) => q` and elimination `p(v)` (`rules.md` §B.1, §C.2), written as the quantifier primary of `grammar.md` §2.9; laws that use it are plain `proved`, and the signatures in §5.2 to §5.4 are normative.
- **L-induct-2: shape of the unsigned principle.** **Resolved (group C):** keep the predecessor form; add `induct_u32_succ` only on demand. Chosen: predecessor form with `holds(k != 0)` (§5.2), no prelude law. Alternative: textbook `motive(k) -> motive(k + 1)`, which needs the prelude entry `n - 1 + 1 == n` per width (assumed, domain over 2^20) and a wrap-case obligation for users. Recommendation: keep the predecessor form, and add `induct_u32_succ` only if users ask.
- **L-induct-3: tagged-union principles.** **Deferred (group C):** generated principles for user enums; users write the recursive proof def. Only `Option` and `Result` are provided. A generated principle for any user enum needs reflection (`std/meta` `variants_of`) and identifier synthesis (`meta.ident`, `meta.concat`, available since Q168, so the blocker is gone; the open point is whether to provide generated principles at all). Recommendation: defer; users write the recursive proof def over the payload (§5.4).
- **L-induct-4: differences from the anchor.** **Resolved (Q151):** `rules.md` §G.3 is illustrative and now reads `induct_u32(motive, n, base, step) -> motive(n)`, which is this file's order (value parameters `motive, n` before the hypotheses `base, step`, §B.2).
- **L-induct-5: further patterns of §I.1.** **Deferred (group C):** added on demand, each as a law with a `comptime fn` proof. Case analysis on a `match`, the reflexive-symmetric closure of `eq`, signed and `char` induction, strong (course-of-values) induction and `cong2`. Recommendation: add on demand, each as a law with a `comptime fn` proof, no change to the core.
- **L-induct-6: function-valued law parameters.** **Resolved (Q151):** `rules.md` §C.5 states that a law may take capture-free function values (or `comptime fn` functions returning `prop`) as parameters, first-order only, abstract ones neutral; such laws are discharged `by proof`, `by assume` or `by check`, and `by test` is an error.
