# SIR (SafeC intermediate representation)

Status: placeholder
Owner: M5 (SIR and the borrow checker)

SIR sits between the typed core and the generated C: it is the form the
borrow checker runs on and the form later passes report against.

What the spec already fixes:

- `spec/borrow-checker.md` (ownership, moves, borrows, lifetimes and the
  checker's rules) is normative for what SIR must preserve.
- `spec/rules.md` §D.3 states the core/SIR obligations the checker depends
  on (laws, contracts, satisfactions).
- `spec/language.md` §12 (`unsafe`) and §14.4 (run-time traps) bound what
  may remain explicit in SIR.

M5 states the SIR node set, the invariants, and the dump form used by
`--dump-sir` tests. This file is replaced by that text.
