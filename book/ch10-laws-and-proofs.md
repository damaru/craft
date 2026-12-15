# Chapter 10. Laws, Contracts, and Proofs

SafeC integrates contracts (`requires`/`ensures`), property testing (`by test`), and constructive proofs (`by proof`) directly into the compiler (`spec/rules.md`). Propositions and proofs are erased before C99 lowering; only undischarged `requires` checks lower to runtime traps.

## 10.1 Function Contracts and Static `requires` Discharge

A function may attach `requires(e)` preconditions and `ensures((r) => e)` postconditions (`book/examples/ch-10/contracts.sc`):

```
fn div_pos(a: u32, b: u32) -> u32
    requires(b != 0)
    ensures((r) => r <= a)
    by test(sample(10000))
{
    return a / b;
}

fn safe_ratio(a: u32, b: u32) -> u32 {
    if b != 0 {
        return div_pos(a, b);
    }
    return 0;
}

fn main() -> i32 {
    return safe_ratio(42, 6) as i32;
}
```

- Every `ensures` requires a discharge mode (`by proof`, `by test(D)`, `by assume("reason")`, or `by check(name)`). `old(x)` inside `ensures` refers to the entry value of a `Copy` `mut` parameter.
- At call sites in ordinary code, `requires` is checked by the fuel-free structural judgment `G |- e ==> b` (`rules.md` §C.3a), invalidated whenever a `Mut` loan overlapping a fact variable is created. Inside `if b != 0`, `div_pos(a, b)` is discharged statically (`proved`) and emits no runtime trap; an unguarded call emits a trap with gate level `runtime`.
- A `requires` that statically evaluates to `false` is a compile error.

## 10.2 Laws, Proof Defs, and Induction

A `law` states a universally quantified proposition of type `prop`, built from `eq(T, a, b)`, `holds(e)` (sugar for `eq(bool, e, true)`), right-associative implication `(P, Q) -> R`, and the quantifiers `forall(x: T, P(x))` and `exists(x: T, P(x))` (`book/examples/ch-10/induction.sc`):

```
fn count_down(n: u32) -> u32 {
    match n {
        0 => { return 0; }
        default => { return count_down(n - 1); }
    }
}

law count_down_zero(n: u32) -> eq(u32, count_down(n), 0) by proof;

comptime fn count_down_zero(n: u32) -> eq(u32, count_down(n), 0) {
    match n {
        0 => { return refl(); }
        default => { return count_down_zero(n - 1); }
    }
}

fn main() -> i32 {
    return count_down(10) as i32;
}
```

- A proof def is a `comptime fn name` returning `prop`; it is checked by the proof core and never executed.
- **Core proof terms (§C.2):** `refl()`, `rewrite(h, p)` (elaborated to an explicit motive in the core file), `absurd(h)`, proof application `p(h)` (and `p(v)` for a `forall` proof, `(x) => q` to build one), `const h: P = e;`, `match`/`if` case refinement, and `todo()` (marks the law `open`).
- **Library patterns (`std/induct`):** `use induct = include(std/induct.sc);` brings the equality lemmas `induct.sym`, `induct.trans`, `induct.cong` and `induct.rewrite_at(T, motive, a, b, h, p)`, the conjunction lemmas `induct.and_intro`, `induct.and_elim_l` and `induct.and_elim_r` over `holds(a && b)`, the induction principles `induct.induct_u32` (and `_u8`, `_u16`, `_u64`, `_usize`) and `induct.induct_slice`, and the case analyses `induct.cases_option` and `induct.cases_result`. They are ordinary proof defs checked once in the library, so an application is checked only for its motive and arguments. For a function that recurses on its argument, such as `count_down` above, the direct recursive proof def is shorter.
- **Termination (§C.4):** every proof def and unfolded function is checked for structural decrease (unsigned `n - 1` under `n != 0`, slice `s[k..]`, tagged-union payload `v` from `match x { Tag(v) => ... }`, range `for`, or `while`/`for` with `decreases(e)`).

## 10.3 Hypothesis Parameters

Laws and proof defs may list proposition-typed parameters after value parameters (`book/examples/ch-10/hypothesis.sc`):

```
fn is_sorted(xs: []i32) -> bool {
    if xs.len <= 1 { return true; }
    if xs[0] > xs[1] { return false; }
    return is_sorted(xs[1..]);
}

law sorted_short(xs: []i32, h: holds(xs.len <= 1)) -> holds(is_sorted(xs)) by proof;

comptime fn sorted_short(xs: []i32, h: holds(xs.len <= 1)) -> holds(is_sorted(xs)) {
    if xs.len <= 1 {
        return refl();
    } else {
        return absurd(h);
    }
}

fn main() -> i32 {
    const a: [1]i32 = [7];
    if is_sorted(a[..]) { return 0; }
    return 1;
}
```

## 10.4 Assumptions, Gate Levels, and `judge`

- **Honest assumption sets (§C.6):** the core has no built-in arithmetic axioms (`x + 0 == x` lives in `prelude/laws.sc`). Any law that depends on a prelude entry, a `tested` lemma, an `assumed` lemma, or an unverified loop is reported `proved assuming: ...`, never `proved`.
- **Deterministic testing:** `by test(all())`, `by test(lo..hi)`, and `by test(sample(n))` (deterministic SplitMix64 with boundary inputs first, `rules.md` §B.2).
- **Build gate:** `--require=LEVEL` enforces `proved` > `tested`/`runtime` > `assumed`. The default is `tested` (accepts `proved`, `tested`, and `runtime`; rejects `assumed`, `open`, and `failed`).
- **Independent verification:** `safec --judge` runs a separate, under-2000-line C99 checker (`judge`) over the emitted core file and recomputes all proofs and assumption sets independently.