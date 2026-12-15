# SafeC Proofs and Laws (redirect)

This file is kept so that existing links resolve. It has no normative content of its own.

- Laws, requirements, satisfactions, contracts (`requires`, `ensures`, `by mode`), the proof language (`refl`, `rewrite`, `absurd`, `todo`, induction), termination, the gate, and the second checker `judge` are specified in `spec/rules.md`, which is normative (language.md Q115).
- `spec/language.md` §9.9 lists the forms and points to `spec/rules.md`; §15.3 gives the gate and exit status; §15.2 lists the E5xx codes (including E515, a `theorem` with a body and a mode other than `by proof`).
- The surface form `theorem` (with an optional body, and inside `requirement` and `satisfy` blocks) is described in `spec/grammar.md` §2.4 and `spec/language.md` §9.9; it desugars to the canonical `law` line and, with a body, a `comptime fn ... -> prop` proof def. `spec/rules.md` and the checker see only the canonical form.
- The syntax is in `spec/grammar.md`.
