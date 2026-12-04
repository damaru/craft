# Proposal: Semantics of `rewrite` in the Proof Core

Status: **Decided: Option A at surface, Option C (explicit motive) in core file, plus library `rewrite_at` (2026-12-04)**
Affects: `spec/rules.md` §C.2, §C.3; `spec/language.md` §9.9.

## Problem

§C.2 defines the only general equality step in the core:

> `rewrite(h, p)` checks against goal `G` when `h: eq(T, a, b)`; every occurrence of `a`'s normal form in `G` is replaced by `b`, giving `G'`, and `p` must check against `G'`.

Four things are left undefined:

1. **Which occurrences.** Every occurrence, or one chosen by position? The current wording says every, which makes `rewrite` unusable when only one subterm may change (for example rewriting one of two identical arguments).
2. **Binders.** Whether occurrence replacement descends under `(x) => ...` and under `exists(x: T, P(x))`, and how capture avoidance is handled.
3. **Types.** A goal may contain type arguments, and §G.5 makes them part of equality. Whether `rewrite` descends into type arguments and into the assumed types of hypotheses is not stated.
4. **No occurrence.** What `rewrite(h, p)` does when `a` does not occur in `G` (succeed and leave `G` unchanged, or error).

This is the main proof term, so an ambiguity here is an ambiguity in what any proof means.

## Options

### A. All occurrences, capture-avoiding, everywhere

Replace every occurrence of `a`'s normal form in `G`, including under binders (renaming to avoid capture) and inside type arguments. If `a` does not occur, `G' = G`.

- Pros: shortest definition; one rule; matches the current wording; enough for the worked examples.
- Cons: cannot rewrite one of several identical occurrences; users must reshape goals with library lemmas (`cong`) to work around it; rewriting under binders is the hardest case to implement correctly and the easiest to get wrong.

### B. One selected occurrence

`rewrite(h, n, p)` replaces the `n`-th occurrence; `n` is a positional index into the goal's term tree, assigned by the core file so the writer does not count by hand.

- Pros: precise; matches Coq's `rewrite at`.
- Cons: positions are brittle and editorial; not a meaning a human can check by reading; the core file carries a number that `judge` must interpret identically.

### C. Explicit motive

`rewrite(motive, h, p)` where `motive: (x) => Prop`, `h: eq(T, a, b)`, and `p` checks against `motive(b)`, while the goal must be `motive(a)` up to conversion.

- Pros: fully general; handles occurrences under binders and non-uniform positions; the motive is a proposition-valued function, which Q-P1 option B already allows (G.3 uses motives); `judge` checks one substitution, not a traversal.
- Cons: verbose for the common case; the writer must state the motive, which is exactly the work `rewrite` is meant to save.

### D. Directional and reflexive only

Keep `rewrite(h, p)` as all-occurrences but require `h` to be oriented `a -> b` (`h: eq(T, a, b)`), and add library lemmas `sym`/`trans`/`cong` for everything else. Add no new core term.

- Pros: smallest core; direction is already fixed by the argument order.
- Cons: does not settle 2 to 4; the `cong` workaround still needs a motive or a restricted congruence rule.

## Recommendation

**Option A at the surface, elaborating to Option C (explicit motive) in the core file, plus `rewrite_at` as a library lemma.**

Note: §D.3 already specifies that the core file records "every `rewrite` with its motive". Making the core file use Option C aligns with §D.3 and keeps `judge` simple (one substitution check, no capture-avoiding traversal in `judge`).

- Surface `rewrite(h, p)` normalises both `G` and `a`, abstracts every occurrence of `nf(a)` in `nf(G)` (capture-avoiding, descending under binders and into type arguments; no-op if absent) to form `motive`, checks that `motive` is well-typed, and emits `rewrite(motive, h, p)` into the core file.
- Add `rewrite_at(motive, h, p)` as a library proof def (I.1) for selecting specific occurrences. Because `motive` is an opaque parameter inside `rewrite_at`, `a` occurs only at the argument position of `motive(a)`, so `rewrite_at` is provable from surface `rewrite` without adding trust.
- Keep `rewrite` directional (`a -> b`); `sym` and `trans` stay library lemmas (§C.2).

## Spec changes required

- §C.2: state that `G` and `a` are normalised first, replacement is capture-avoiding, descends under binders and into type arguments, checks that the resulting `G'` is well-typed, and is a no-op when `nf(a)` does not occur.
- §C.2 / §I.1: add `rewrite_at(motive, h, p)` as a library pattern.
- §D.3: confirm that the elaborator lowers surface `rewrite(h, p)` to the motive-annotated `rewrite` that §D.3 already specifies for `judge`.