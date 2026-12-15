# Proposal: Hypothesis Parameters Belong to the Language

Status: **Decided: Option A (2026-12-04)**
Affects: `spec/rules.md` §A, §B.2, §C.2, §C.4; `spec/language.md` §9.9, Annex A.

## Problem

§B.2 defines hypothesis parameters:

> `law name(x: T, h: P) -> Q` states the same proposition as `law name(x: T) -> (P) -> Q`, and the proof def may use either signature.

§C.4's `sorted_short` example uses them, and §B.2 makes them the reason `absurd` works. But `spec/language.md` §9.9 (the normative list of forms) does not mention them, and Annex A does not record §B.2 as decided. §A of `spec/rules.md` still lists them under "Proposed".

So the proof language depends on a form the language document does not have. That is a documentation gap with a visible consequence: the error codes for misusing a hypothesis parameter (in a runtime function, as a `match` scrutinee, in a struct field) are unassigned, and `spec/language.md` cannot reject those programs by reference to a rule.

## Options

### A. Promote hypothesis parameters into `spec/language.md` §9.9 and Annex A

Add to §9.9: a `law` and its proof def may list parameters whose type is a proposition, after the value parameters; at most one name per parameter; such a parameter is erased, cannot be matched or tested, and is not allowed in runtime functions, `const` values or struct fields. Record the decision in Annex A.

- Pros: the language document becomes complete; the rules in §B.2 gain a normative home; error codes get a section to cite; `sorted_short` becomes a valid law.
- Cons: adds a form to the language that only proofs use; §9.9 is already long.

### B. Remove hypothesis parameters

Write every hypothesis as an explicit implication: `law sorted_short(xs: []i32) -> (holds(xs.len <= 1)) -> holds(is_sorted(xs))`, and prove it with a function literal `comptime fn sorted_short(xs: []i32) -> (h: holds(...)) -> holds(...)`.

- Pros: no new form; §B.2 disappears; implication already exists (§B.1).
- Cons: every such law and proof gains a nested function; `absurd` needs the hypothesis applied first; the `C.4` example and `Ord.transitive`'s shape get noisier; §B.2's argument (that the alternative was `bool` hypotheses) no longer records why the form exists.

### C. Keep them in `rules.md` only, as notation

Say in `rules.md` that a proof def may bind hypotheses by name, and that this is a shorthand the language does not know.

- Pros: no change to `spec/language.md`.
- Cons: two documents describe different languages; `judge`'s core file must decide which one it implements; error codes cannot cite a language rule.

## Recommendation

**Option A.** It is the only option under which `spec/language.md` §9.9 remains the single normative list of forms, which is the stated role of §9.9 and of Annex A.

Wording for §9.9 (one bullet):

> A `law` and its proof def may list, after their value parameters, parameters whose type is a proposition. Multiple hypothesis parameters desugar right-associatively: `law name(x: T, h1: P1, h2: P2) -> Q` is the same proposition as `law name(x: T) -> (P1) -> ((P2) -> Q)`. Each hypothesis type may mention only value parameters listed before it (not earlier hypothesis parameters). A hypothesis parameter is erased and exists only in laws, proof defs and function literals inside proof defs; it may not be matched, tested, stored or passed to a runtime function.

## Spec changes required

- `spec/language.md` §9.9: the bullet above.
- `spec/language.md` Annex A: a row recording Q-P1/G.4.7 and the hypothesis-parameter decision.
- `spec/rules.md` §A: move hypothesis parameters from "Proposed" to "Decided".
- `spec/rules.md` §B.2: "proposed" becomes "decided", and cite the section.