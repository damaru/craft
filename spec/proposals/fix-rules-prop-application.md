# Proposal: Application and Currying of Proposition-Valued Functions

Status: **Decided: Option A, scoped strictly to proposition implication (2026-12-04)**
Affects: `spec/rules.md` §B.2, §C.2, §F.2 #6; `spec/language.md` §4.6, §4.8, §9.9.

## Problem

§C.2 gives two application forms that do not obviously agree:

- the table row `p(h1, h2)` checks against `Q` when `p: (P1, P2) -> Q` and `hi: Pi`;
- §B.2 encodes a hypothesis parameter as implication: `law name(x: T, h: P) -> Q` "states the same proposition as `law name(x: T) -> (P) -> Q`".

`spec/language.md` §4.6 says a runtime function type is `(A, B) -> R` (not curried) and `->` is right-associative (so `(A) -> (B) -> R` parses as `(A) -> ((B) -> R)`). For *propositions*, §B.1 writes `(P, Q) -> R` for implication and §F.2 #6 fixes the reading as `(P) -> ((Q) -> R)`. Under that reading, a proof of `(P1, P2) -> Q` is a one-argument proof function returning a proof function, so `p(h1, h2)` is two applications, and `p(h1)` alone is a proof of `(P2) -> Q`. Nothing says this, and §C.2's table does not define unary application on a partial result.

Consequences: a proof def for a hypothesis-parameter law cannot be written unless chained application exists; the `exists_elim` binder form `(x, h) => q` has the same question; and `judge` must implement whatever the table says.

## Options

### A. All application is unary; multi-argument syntax is sugar

`p(h1, h2, ..., hn)` is sugar for `p(h1)(h2)...(hn)`. The core rule is `p: (P) -> Q, h: P` gives `p(h): Q`. A function type `(P1, P2) -> Q` is `(P1) -> ((P2) -> Q)`.

- Pros: consistent with §4.6 and §F.2 #6; one rule; partial application falls out, which §B.2's encoding needs; `judge` implements substitution once.
- Cons: the table's "each `hi: Pi`" must be restated as nested applications; a reader has to know the sugar.

### B. Genuine multi-argument function types

Make `(P1, P2) -> Q` a distinct constructor whose application takes exactly two arguments; `(P1) -> (P2) -> Q` is a different type. (§F.2 #6 would be reversed.)

- Pros: the table is literally true; no sugar.
- Cons: contradicts `spec/language.md` §4.6/§4.8 and §F.2 #6; two function-type constructors and two application rules; §B.2's equivalence between the two law spellings becomes false.

### C. Full-arity application only

`p(h1, h2)` is allowed when `p` has exactly two parameters; partial application is not a term. Hypothesis parameters are then passed at the call (`name(args, p)`), and a law written `-> (P) -> Q` must be proved as a function literal.

- Pros: simplest checker; the table stays as written.
- Cons: §B.2's "same proposition" claim is weakened to "same proposition when fully applied"; higher-order library lemmas and `exists_elim`'s `(x, h) => q` then need their own rules.

## Recommendation

**Option A, scoped strictly to proposition implication (not runtime function types in §4.6).** State in §C.2:

- for `prop`-valued implication, application is unary; `p(h1, ..., hn)` is sugar for left-nested application `p(h1)...(hn)`;
- `(P1, P2) -> Q` denotes `(P1) -> ((P2) -> Q)` (already §F.2 #6), whereas runtime function types `(A, B) -> R` in §4.6 remain uncurried;
- the result of a partial proof application has the remaining implication type and may be stored in a `const` binding inside a proof def.

Then the table row is a derived rule, and §B.2's equivalence is literal.

## Spec changes required

- §C.2: replace the `p(h1, h2)` row with the unary rule and the multi-argument sugar, explicitly scoped to propositions.
- §B.2: note that `name(args, p)` is `name(args)(p)`.
- §D.3: the core file stores unary applications `app(p, h)` (desugared from multi-argument syntax), so `judge` handles both full and partial applications with one rule.