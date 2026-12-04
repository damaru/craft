# Proposal: Where a Law, Its Proof and the Code It Talks About Live

Status: **Decided: Option A (2026-12-04)**
Affects: `spec/rules.md` §B.2, §B.8, §B.9, §D.3, §H.3; `spec/language.md` §3.3, §6.6, §9.9.

## Problem

Nothing in either document says which translation unit a `law` belongs to, or which unit may hold its proof def. The question is not cosmetic, because a law has to *see the body* of every function its proposition unfolds: `by test(all())` calls the function at compile time, and `by proof` unfolds it in the checker (C.3) and puts that body into the core file for `judge` (D.3).

The current text is already inconsistent on this point. §B.8's report reads:

```
sort.ensures       tested over sample(10000) of [8]i32   sort.sc:9
sort_sorted        tested over sample(10000) of [8]i32   laws.sc:1
```

`sort` is declared `fn sort`, with no `pub`. Under `spec/language.md` §3.3 and §6.6 every top-level item is private to its translation unit, so a `law` in `laws.sc` cannot even name `sort`, let alone call it. Either the report is wrong or the visibility rule is.

The same gap affects §B.2 (`law name ... by proof` and a proof def "with the same name and the same signature exists"), language §3.1 ("a law and its proof def ... are one entity and share a name"), and §B.9 (prelude laws are a special file `prelude/laws.sc`, which is the one arrangement that is stated).

## Options

### A. Same-unit rule

A `law` is an item of the translation unit that declares every function its proposition unfolds; its proof def is an item of the same translation unit. A law that names a function from another unit is an error, reported with the law's unit and the declaring unit. Private functions are provable inside their own unit; a library proves its own laws and exposes them only through the `ensures` clauses on its `pub` functions.

- Pros: every body the checker needs is present, so `by test` and `by proof` both work and the core file is complete by construction; privacy keeps its meaning; no interface-trust rule is needed; the report's location column is the law's unit, and the file/line is unambiguous.
- Cons: a law written in a separate file must `include` the declaring file, which splices it into the unit and can duplicate private definitions if that file is also compiled as a unit; a consumer cannot write a law about a library function except through its `ensures`; the §B.8 report must be corrected to one unit (or `laws.sc` must `include("sort.sc")`).

### B. Whole-program checking

Laws may live in any unit and name any function; the proof checker is given the whole program, and separate compilation does not apply to proof checking.

- Pros: matches the §B.8 report as written; convenient for test files.
- Cons: a library consumer re-checks (and trusts the bodies of) the library; the per-unit pipeline of §2.2 and the "one core file" scope of D.3 no longer hold; private visibility becomes irrelevant to proofs, which is a second visibility regime that nothing states.

### C. Cross-unit laws over `pub` functions, using contracts

A law may name a `pub` function from another unit, but the checker may not unfold it. The law is checked against that function's `ensures` clause as an assumption, and is therefore at most `proved assuming: f.ensures` (C.6).

- Pros: works with separate compilation; keeps the callee's body and privacy intact; gives a place for laws about abstract implementations.
- Cons: such a law proves nothing about the body, so `sort_sorted` becomes trivially `proved assuming` on `sort.ensures`, which is the same claim restated (`is_sorted`); it needs a rule for importing a contract's proposition across units and for the callee's assumption set; it cannot be `proved` even when the body is correct.

### D. Same unit for the law; proof def elsewhere

The law is in the declaring unit; `by proof(unit.name)` may point at a proof def in another unit.

- Pros: separates proof code from implementation in large projects.
- Cons: the checker still needs the callee bodies, so the proof unit must see them; it adds a cross-unit proof-reference form and a rule for which unit's assumption set the law inherits; no benefit over A for the stated scope.

## Recommendation

**Option A, stated in terms of translation units, with the prelude as the only exception.**

- `spec/language.md` §3.3 or §9.9: a `law` and its proof def are items of one translation unit, which must contain the declaration (and body) of every function the law's proposition unfolds. A file brought in by `include` is part of that unit (so included library helpers are unfolded normally); a file compiled as a separate translation unit is not. A `satisfy` block's `law` lines already live in the type's declaring unit (§H.3), which is consistent with this rule.
- `spec/rules.md` §B.2: replace "exists" with "exists in the same translation unit", and cite the rule.
- §B.8: change `laws.sc:1` to `sort.sc:10`, or add `include("sort.sc")` at the top of `laws.sc` and say that the report names the file, not the unit. The first is less confusing.
- §B.9: keep `prelude/laws.sc` as the stated exception; its entries are checked when the prelude is built, and the prelude is one unit.
- §D.3: state that the core file is complete because the checker only ever unfolds functions in the law's unit.

If cross-unit laws are wanted later, Option C is the only sound form; it must not be mixed with A silently.

## Spec changes required

- `spec/language.md` §3.3 / §9.9: the same-unit sentence for laws and proof defs.
- `spec/rules.md` §B.2, §B.8, §B.9, §D.3: as above.
- `spec/rules.md` §H.3: note that satisfactions already follow a same-unit rule for a different reason (coherence), so the two rules together put all proof-bearing items in the declaring unit.