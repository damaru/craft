# Proposal: Proof Checker Extensions

Status: **Open (needs a decision)**
Affects: `spec/rules.md` §C.2, §C.3, §C.6, §H.4, "Still open".

## Problem

Two proof-checker items remain open in `spec/rules.md`:
1. **Generic proofs inside requirements:** writing a generic law `law max_ge(T: type, a: T, b: T) where Ord(T) -> ...` that cites `Ord.transitive` as a hypothesis. The assumption set of `max_ge` then depends on the discharge mode of `Ord(T)`'s laws at each concrete instantiation.
2. **Fact combination / `absurd` contradiction rules:** in §C.3, facts do not combine — e.g. `(x == 0, false)` on `u32` does not give `x > 0`, and a `default` arm after all 256 `u8` literals is not recognised as unreachable.

## Options

### A. Parametric assumption sets + opt-in library lemmas (keep core tiny)
- **Generic proofs:** allow a `law` constrained by `where R(T)` to cite `R`'s laws as hypotheses. Check the proof once parametrically (treating `R`'s laws as abstract hypotheses). At each concrete instantiation `R(ConcreteT)`, substitute the satisfaction's actual assumption set for `R`'s laws into the caller's assumption set (C.6).
- **Fact combination:** keep §C.3's core free of arithmetic rules (§G.2). Provide a small prelude lemma `u32_ne_zero_gt_zero` (tested or assumed in `prelude/laws.sc`) rather than baking integer inequalities into `absurd`.
- Pros: preserves `judge`'s under-2000-line target (§D.3); parametric proofs are checked once, not re-checked per instantiation.
- Cons: users must explicitly invoke prelude lemmas for `x != 0 => x > 0`.

### B. Add a finite-domain / unsigned-inequality decision rule to `absurd`
- Extend `absurd` in §C.2/§C.3 to recognise contradictions among linear inequalities and finite-width enumerations.
- Pros: fewer explicit lemma calls in proofs.
- Cons: grows the trusted core and `judge` significantly; violates §G.2 ("the core has no arithmetic rules").

## Recommendation

**Option A.** Parametric checking with per-instantiation assumption-set substitution solves generic proofs cleanly without growing `judge`, and keeping arithmetic out of §C.3 preserves §G.2.