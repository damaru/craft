// ============================================================================
// STATUS: EARLY DRAFT — verified with `safec check` only (NOT runtime-tested).
// This module was drafted during the M7 proof ergonomics pass (proposal #16)
// and MUST be reviewed and runtime-tested once M7e `by check(Goal)` lands.
//
// REVISIT-M7-RULES:
//   - `ring`: proof-producing comptime checker that normalizes wrapping
//     integer ring expressions (assoc, comm, dist, identity, neg) and emits
//     core `rewrite` proof terms over `prelude/laws.sc` (zero TCB growth in
//     `judge`).
//   - `calc`: equational-reasoning chain macro desugaring top-to-bottom steps
//     into nested `rewrite` calls.
// ============================================================================

use meta = include(std/meta.sc);

// Verdict tags for `by check(name)` checkers (spec/rules.md §B.6).
pub enum VerdictKind {
    Pass,
    Proof,
    Fail,
}

// Placeholder proof-producing ring checker descriptor.
// TODO(M7e): upgrade to `pub comptime fn ring(goal: meta.Goal) -> Verdict`
// synthesizing core `rewrite` chains over `prelude/laws.sc`.
pub fn ring_name() -> str(static) {
    return "std/proof.ring";
}

// Equational-reasoning step helper descriptor.
pub fn calc_name() -> str(static) {
    return "std/proof.calc";
}
