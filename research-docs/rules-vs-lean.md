# Craft rules compared with Lean

Status: background comparison, not normative; updated 2026-12-23 to current
Craft proof terminology. The rules themselves are in `spec/rules.md`. Facts
about Lean come from the Wikipedia article on Lean (proof assistant), read in
December 2026.

## 1. Two different jobs

Lean is a proof assistant and a functional programming language. It is based on
the calculus of constructions with inductive types, and it is strict, purely
functional and dependently typed. Its purpose is to state mathematics and
programs in one foundational logic and to check proofs against it. Its library,
mathlib, has formalised over 210,000 theorems and 100,000 definitions as of
May 2025.

Craft's rules are narrower. They state and check properties of Craft's own code:
theorems/laws over functions, contracts on signatures, satisfactions of requirements, and
the borrow obligations of `spec/borrow-checker.md`. A proof is a term of a
proposition that the program's own functions define (`spec/rules.md` B.1, C.1).
Craft does not aim to formalise mathematics. Its target is "this program meets
this property, under these stated assumptions".

## 2. What the two share

| Idea | Lean | Craft |
|---|---|---|
| Proofs are terms | Propositions are types; a proof is a term of that type | A proof is a `comptime fn` whose result is a `prop` (or the body of a `theorem`), checked, never run (C.1, language §3.1) |
| Definitional equality | The kernel accepts two terms as equal when they reduce to the same form | `refl()` is accepted when both sides have the same normal form under the interpreter (C.3) |
| Dependent types | Types may mention values | Propositions may mention values in types (G.0, G.5) |
| Induction by recursion | Recursive definitions, checked for termination | Recursive proof definitions, checked by a structural test (C.4) |
| Small checked core | A small kernel checks every proof | The normaliser and proof checker form the trusted core (D.3) |

The shared part is the most important one: both systems check a proof by
evaluating terms and comparing their normal forms, not by searching.

## 3. Where they differ

**One logic or many rules.** Lean has one foundational logic, and all proofs
live in it. Craft has no foundational logic. Its propositions are the rules of
`spec/rules.md` (laws, contracts, satisfactions), and each rests on a stated
list of assumptions: the prelude laws of B.9. A Craft theorem (the checker's
law obligation) can be `proved`, `proved assuming` a prelude entry, `tested`,
`assumed`, or `checked by` a user checker (C.6). The surface spelling is
`theorem`; `comptime fn name(...) -> prop` is the canonical proof definition.
Lean has no such graded status; a theorem is either proved in the kernel or not.

**Tactics.** Lean's usual style is tactic mode: `intro`, `apply`, `exact`,
`grind`, and similar commands that build a term step by step. Craft has no
tactics. Its proofs are terms written in the language as `comptime fn` proof
definitions or `theorem` bodies: `refl()`, `rewrite`, `match`, `if`, and calls
to lemmas (C.2). This keeps the proof language small, at the cost of more
writing for each proof.

**Automation.** Lean's `grind` tactic uses techniques from SMT solvers. Craft
has no SMT or decision procedure in its core. Integer identities that need an
algebraic step, such as `x + 0 == x`, are prelude entries (B.9), not steps the
checker finds. Decision procedures may be added later as user checkers that
return proof terms (B.6, G.2), outside the core.

**Trust.** Lean trusts its kernel and the foundational theory. When only the
main checker runs, Craft trusts the parser, elaborator, interpreter/normaliser,
proof checker, borrow rules, and the ordinary-code `requires` judgment; before
discharge certificates are checked, `judge` does not re-check that judgment
(D.3). The prelude list (B.9) is explicit rather than silently trusted, and
each law obligation carries its own assumption set (C.6). A second, independent
program, `judge`, rechecks each claimed proof from a core file, with its own
evaluator, conversion check, termination check and assumption sets (D.3). Lean
has no second checker of this kind; its safety rests on the kernel's size and
review.

**Scope of the library.** Lean's library is large and mathematical (mathlib). A
Craft library would be an ordinary Craft library with proof patterns for common
rule shapes, such as induction principles and congruence (rules I.1). Craft does
not need a mathematical library to do its job.

**Equality of types.** Lean's type checker compares types by definitional
equality inside one theory. Craft compares types in the same way, but a neutral
type (one whose call cannot be reduced) is equal only to an identical written
form, and anything else is an error that asks for a fact (G.5.3). The checker
does not guess.

## 4. What the 2026 history of Lean teaches

The Lean article records two events from 2026 that matter for Craft:

- AI tools that look for bugs in software were pointed at Lean, and they found
  several loopholes, which were then fixed.
- A purported disproof of the Collatz conjecture was announced as verified in
  Lean. It was soon found to rely on a bug in Lean, and once the bug was fixed,
  the proof was invalid.

Both events show that a machine-checked result is only as trustworthy as the
checker and the assumptions behind it. Craft's response is already in the spec:

- the second checker `judge` re-runs the proofs with its own evaluator (D.3);
- every theorem/law obligation reports its status and its assumption set (C.6), so an unproved
  assumption cannot hide inside a `proved` result;
- the trusted list is a file with a hash, which `judge` checks (B.9).

## 5. Ideas not adopted

- **Tactics.** Terms only. Tactics would enlarge the language that a reader must
  understand, and they add no new trust.
- **A foundational type theory.** Craft's propositions are about Craft code, so
  a general logic is not needed.
- **SMT automation in the core.** It would enlarge the trusted core. It may come
  later as a user checker, outside the core.

## 6. Ideas worth keeping in view

- Lean keeps its kernel small and separate from its elaborator. Craft's phase
  split (D.1) follows the same idea: the checker reads a checked, expanded
  program, not raw syntax.
- Lean's library is organised around one large shared development. Craft's
  equivalent is the prelude (B.9), which is kept short for the same reason.

## 7. Summary

Lean and Craft both check proofs by evaluating terms, and both rely on a small
trusted core. They differ in purpose. Lean formalises mathematics in one
foundational logic with tactics and a large library. Craft checks properties of
its own code, with graded statuses, explicit assumptions, and a second checker.
The 2026 Collatz episode in Lean is a reminder that the checker is part of the
claim, which is why Craft keeps `judge` and the assumption sets.
