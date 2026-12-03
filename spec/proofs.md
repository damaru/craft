# SafeC Proofs and Laws

Status: placeholder. The proof and law syntax is not decided, and no section of this document
is normative yet. The language document (`spec/language.md`, section 9.8) refers here for
the form of laws, contracts, and proofs.

## Questions this document must answer

- The form of a law or contract: `law NAME over T { expr }` is the prototype's guess
  (`experiments/prototype/docs/prototype-plan.md`, decision 5); the language has no form yet.
- Tested versus proved: a law is TESTED over a finite or sampled domain, and PROVED only by a
  checked proof (FR-22.7). The proof form is open.
- Constraint kinds in a `where` clause (FR-22.3, FR-22.4), and their catalogue.
- Checker semantics for user checkers (FR-20.5): what a checker may read and return.
- Termination of compile-time code (F2) and recursion in proofs.
- How a failed proof is reported (REQ-21).

## Related

- `requirements.md`: REQ-22 (generic functions, templates, constraints), FR-20.5 (checkers).
- `research-docs/candidates.md`: F4 (laws as checked contracts), F2 (termination).
- `spec/borrow-checker.md`: the borrow rules, which the prototype implements as obligations.
