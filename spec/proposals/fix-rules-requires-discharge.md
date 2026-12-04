# Proposal: Discharge of `requires` in Ordinary Code

Status: **Decided: Mitigated option B (2026-12-04)**
Affects: `spec/rules.md` §B.4, §C.3, §G.4.5, §G.4.6, §D.1, §D.3; `spec/language.md` §7.1, §9.9.

## Problem

Three places state that a call's `requires` is discharged statically "under the caller's facts":

- §B.4: "A call is reported as proved only when its `requires`, with the arguments substituted, normalises to `true` under the caller's facts (C.3, G.4.6)."
- §G.4.6: "`requires` is discharged statically at each call site by facts in scope (C.3). If it cannot be discharged, it becomes an obligation."
- `spec/language.md` §9.9 repeats the promise.

But §C.3 defines facts only inside proof defs: they come from `match` arms, `if`/`else`, and fall-through after a `return`. Nothing states what facts the ordinary (non-proof) checker carries at a call site, or whether the ordinary checker runs the normaliser at all. So the rule that decides whether a call is `proved` or a run-time trap has no defined input in the common case.

This matters because §B.4 gives run-time `requires` the level `assumed` (§G.4.5), and the default gate is now `tested`. Under the current text, whether a program builds by default can depend on an undefined notion of "caller's facts".

## Options

### A. Only closed normalisation

At a call site, substitute the arguments, normalise, and accept only when the result is a closed `true`. Anything else becomes a run-time check.

- Pros: trivial to specify; no path sensitivity; no new trusted reasoning.
- Cons: loses the obvious cases (`if n > 0 { f(n) }` where `f` requires `n > 0`); every non-literal call site fails `--require=proved` even for trivially guarded calls.

### B. Reuse the C.3 fact model in every function (mitigated below)

Every function carries the same fact set C.3 defines: from `if`/`else`, `match` arms, fall-through after a `return`, and loop conditions, but ordinary call sites use a small structural judgment (§C.3a) rather than the proof normaliser.

- Pros: one fact model for the whole language; static discharge works for guard-shaped code without depending on the proof normaliser or fuel.
- Cons: adds a small trusted discharge relation that `judge` does not re-check; less coverage than full normalisation; mutation requires a stricter fact grammar and invalidation rules.

### C. Add explicit `assert`/`assume` statements

Require the programmer to write `assert(n > 0);` (checked, obligation) and `assume(n > 0);` (trusted, recorded as an assumption) before the call.

- Pros: fully explicit (design rule 2); no inference; assumptions are visible in the report with the rest of the assumption set.
- Cons: new statement forms; `assume` in ordinary code is a new trusted escape hatch that needs its own gate level; every C idiom needs a line of annotation.

### D. Full predicate reasoning

Discharge `requires` by an SMT-style prover or abstract interpretation.

- Pros: discharges the most calls.
- Cons: contradicts §D.1/D.3 (small auditable core, independent second check) and §G.2 ("the core has no arithmetic rules").

## Recommendation: Mitigated Option B

Share C.3's fact model, but separate the ordinary decision procedure from the proof normaliser.

### M1. Two-sided structural judgment `G |- e ==> b` (§C.3a)

Ordinary call sites use a separate two-sided judgment `G |- e ==> b` (`b in {true, false}`):

- `(fact)`: if `(e, b)` is in `G`, then `G |- e ==> b`.
- `(not)`: `G |- !e ==> !b` when `G |- e ==> b`.
- `(and)`: `G |- e1 && e2 ==> true` when both yield `true`; `false` when either yields `false`.
- `(or)`: `G |- e1 || e2 ==> true` when either yields `true`; `false` when both yield `false`.
- `(eq-bool)`: `==` and `!=` on `bool` follow truth-table rules; given `(x == c, false)`, `x != c ==> true`.
- `(closed)`: a closed `e` with no user calls is evaluated once under §4.1/§7.1 semantics; if it traps, the judgment does not hold (it does not discharge `requires`).
- No unfolding of a call with a free variable, no prelude law (B.9), no arithmetic identity.

The judgment is structural and finishes in one pass, with no fuel and no dependency on §G.5. A call term that is *syntactically* the required proposition is discharged by `(fact)` without unfolding, so `if is_positive(n) { f(n) }` works for `requires(is_positive(n))` when `is_positive` is C.5-pure (M3).

`judge` never sees ordinary code, so §C.3a is trusted like the borrow rules and must be listed in §D.3 (target: under 100 lines of code). At a call site, if `G |- req ==> false`, reject at compile time (generalising B.4's closed-`false` rule); if `G |- req ==> true`, discharge statically (`proved`); otherwise emit the run-time trap.

### M2. Loop facts and `match` in ordinary code

- **Loop-entry invalidation:** before checking a loop body (and before a C-`for` step), drop from `G` every fact mentioning any variable assigned or passed as `mut`/`^` anywhere in the loop body (or `step`). Without this, a pre-loop fact `x > 0` would unsoundly survive into iteration 2 after `x = x - 1` at the end of the body.
- **`while e` and C-`for (init; e; step)`:** after loop-entry invalidation, inside the body add `(e, true)` (if `e` is well-formed per M3); after the loop, add `(e, false)` unless the body contains a `break` that exits this loop (`continue` is safe because `e` is re-evaluated).
- **Range `for i in lo..hi` and element `for x in s`:** add no fact (bounds are arithmetic, which §G.2 excludes). `decreases(e)` adds no fact.
- **`match x`:** in ordinary code, `x` may be a `var` local; do not substitute `x := ci` into the arm as C.3 does for immutable proof parameters. Instead add `(x == ci, true)` to `G`, so M3's assignment-invalidation rule drops it if `x` is reassigned.

### M3. Purity, mutation, and aliasing

Because ordinary code has writes (unlike C.5 proof defs), a fact term is well-formed only if:

- it contains no dereference, no index, and no `mut`/`^` argument;
- it mentions only `const` bindings, value parameters, `var` locals, and field reads of `ref` bindings — never a `mut` parameter, an `own`/`gc`/`ptr` binding, or a `var` global;
- any function call inside the term is C.5-pure (no `var` globals, no `unsafe`, no FFI, no `mut` writes).

Invalidation rules:

- Any condition (`if`, `while`, `for`) containing an impure call or a `mut`/`^` argument forms no fact, and invalidates affected variables before entering the branch/loop body.
- Assignment to `v` drops every fact whose term contains `v`.
- A call with a `mut` or `^` argument containing `v` drops every fact containing `v`.
- Entering an `unsafe` block clears `G` and forms no facts; nothing from inside escapes.

### M4. Gate level of a run-time check

B.4 and G.4.5 currently give a run-time `requires` check the level `assumed`, which fails the default `--require=tested` gate and rejects B.7's `directory["John"]` and `cat.sc`-shaped code. However, labelling it `tested` misstates FR-22.7 ("tested over a stated domain"), because at compile time zero executions have occurred.

**Fix:** add a distinct obligation level `runtime` (reported as `checked at run time`), ranked at the same gate tier as `tested`: accepted by default `--require=tested`, rejected by `--require=proved`. `assumed` stays for `by assume`, `checked by`, and `termination of f`.

### M5. Coverage limit

Static discharge is exact-term matching plus `!`, `&&`, `||`, `==`, and non-trapping closed evaluation. `if n >= 1` with `requires(n > 0)` is not discharged. The report prints `checked at run time`, keeping coverage visible.

## Spec changes required

- §C.3a (new): `G |- e ==> b`, the fact grammar, purity/invalidation rules (M3), loop-entry invalidation and loop/`match` rules (M2), and the split between proof defs (normaliser) and ordinary code (§C.3a).
- §B.4: discharge is by §C.3a; `G |- req ==> false` is a compile-time error; a run-time check has level `runtime`.
- §G.4.5: add `runtime` ranked with `tested` (accepted by default, rejected by `--require=proved`).
- §G.4.6: cite §C.3a and replace `assumed` with `runtime`.
- §D.1: add fact computation and call-site discharge to step 7 before obligations are created.
- §D.3: list §C.3a in the trusted set (under 100 lines); state that `judge` does not check ordinary code.
- `spec/language.md` §9.9: state that call-site `requires` is discharged only by §C.3a, otherwise traps.