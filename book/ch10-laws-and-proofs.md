# Chapter 10. Laws, Contracts, and Proofs

Craft integrates function contracts (`requires`/`ensures`), deterministic property testing (`by test`), and constructive machine-checked proofs (`by proof`) directly into the compiler (`spec/rules.md`). Propositions and proofs are checked in Step 7 and **erased completely** before C99 emission — zero runtime overhead except for undischarged `requires` checks, which lower to deterministic runtime traps.

> **New to formal proofs?** This chapter gives the concise reference. [Chapter 10.1](ch10.1-laws-and-proofs.md) walks through every proof term step by step with worked examples and a troubleshooting cheat sheet.

## 10.1 Function Contracts and Static `requires` Discharge

Functions can attach `requires(e)` preconditions and `ensures((r) => e)` postconditions (`book/examples/ch-10/contracts.craft`):

```craft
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

Contract rules:

- **Contract purity (E513):** expressions inside `requires` and `ensures` (and functions they call) must be contract-pure — no side effects, no mutation, no `unsafe`, no I/O.
- **Discharge mode on `ensures`:** whenever a function has one or more `ensures` clauses, it must declare a discharge mode: `by proof`, `by test(D)`, `by assume("reason")`, or `by check(name)`.
- **`old(x)` (E510):** inside `ensures`, `old(x)` refers to the entry value of a `Copy` `mut` parameter `x` (using `old(x)` outside `ensures` or on a non-`mut` parameter is **E510**).
- **Static `requires` discharge (`C.3a`):** at every call site in ordinary code, Craft checks `requires(e)` using the tiny, fuel-free structural judgment `G |- e ==> b` (`spec/rules.md` §C.3a). Enclosing `if`/`match` guards add facts to `G`, and creating a `Mut` loan overlapping a variable invalidates facts mentioning it. Inside `if b != 0`, `div_pos(a, b)` is discharged statically (`proved`) with **no** runtime trap emitted. An unguarded call emits a runtime trap (tier `runtime`). A `requires` that statically evaluates to `false` is a compile error.

## 10.2 Theorems, Laws, Proof Defs, and Induction

A standalone claim is written with the **`theorem`** head:

```craft
theorem name(params) -> P [by mode] (; | block)
```

Underneath, `theorem` is surface syntax for a canonical pair:

1. A **`law`** declaration — the obligation (proposition, discharge mode, report entry, gate level):
   `law count_down_zero(n: u32) -> eq(u32, count_down(n), 0) by proof;`
2. A **`comptime fn`** proof def — the evidence (a compile-time function returning `prop`, checked by the proof core and never executed):
   `comptime fn count_down_zero(n: u32) -> eq(u32, count_down(n), 0) { ... }`

The proof checker, `judge`, and `spec/rules.md` see only that canonical pair. Three rules follow immediately:

- **A body implies `by proof` (E515):** combining a body with any other mode (`theorem f(...) -> P by test(all()) { ... }`) is error **E515**.
- **No body, with mode:** `theorem f(...) -> P by test(all());` or `by assume("...");` states the claim and its non-proof discharge mode.
- **No body, no mode = `open`:** `theorem f(...) -> P;` (outside a `requirement`) is reported `open` and fails every build gate until you supply a body or a mode. (`pub` on a `theorem` exports the `law`; the proof def stays unit-local. The older `law ... by mode;` spelling remains accepted as a deprecated alias.)

Here is an inductive proof over `u32` (`book/examples/ch-10/induction.craft`):

```craft
fn count_down(n: u32) -> u32 {
    match n {
        0 => { return 0; }
        default => { return count_down(n - 1); }
    }
}

theorem count_down_zero(n: u32) -> eq(u32, count_down(n), 0) {
    match n {
        0 => { return refl(); }
        default => { return count_down_zero(n - 1); }
    }
}

fn main() -> i32 {
    return count_down(10) as i32;
}
```

### Core Proof Terms and Library Patterns

- **Core proof terms (`spec/rules.md` §C.2):**
  - `refl()` — proves `eq(T, a, b)` when `a` and `b` reduce to the same normal form;
  - `rewrite(h, p)` — given `h: eq(T, a, b)`, replaces occurrences of `nf(a)` in the goal with `nf(b)` and checks `p`;
  - `absurd(h)` — proves any goal from a contradictory equality (such as `eq(bool, false, true)`);
  - `(x) => q` / `p(v)` — `forall` introduction and elimination; `p(h)` — implication application;
  - `const h: P = e;`, `match`/`if` case refinement, and `todo()` (prints goal, hypotheses, and facts; marks the theorem `open`).
- **Library lemmas (`std/induct`):** `use induct = include(std/induct.craft);` supplies `sym`, `trans`, `cong`, `rewrite_at(T, motive, a, b, h, p)`, conjunction lemmas (`and_intro`, `and_elim_l`, `and_elim_r`), induction principles (`induct_u8`/`_u16`/`_u32`/`_u64`/`_usize`, `induct_slice`), and `cases_option`/`cases_result`. All are ordinary proof defs verified once in the library.
- **Purity and termination (E503, E504):** proof defs and unfolded functions must be pure (no `unsafe`, FFI, floats, heap owners, `mut` writes, or `var` globals — **E503**) and structurally terminating (**E504**): `n - 1` under `(n == 0, false)`, slice `s[k..]` (`k >= 1`), tagged-union payload `v`, range `for`, or `while`/`for` with `decreases(e)`.

## 10.3 Hypothesis Parameters

Propositions can be passed as compile-time **hypothesis parameters** after value parameters (`book/examples/ch-10/hypothesis.craft`):

```craft
fn is_sorted(xs: []i32) -> bool {
    if xs.len <= 1 { return true; }
    if xs[0] > xs[1] { return false; }
    return is_sorted(xs[1..]);
}

theorem sorted_short(xs: []i32, h: holds(xs.len <= 1)) -> holds(is_sorted(xs)) {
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

In the `if xs.len <= 1` branch, `is_sorted(xs)` unfolds to `true` and `refl()` closes `holds(true)`. In the `else` branch, `(xs.len <= 1, false)` turns `h: holds(xs.len <= 1)` into `eq(bool, false, true)`, so `absurd(h)` closes the impossible branch.

## 10.4 Assumptions, Gate Levels, Requirements, and `judge`

- **Honest assumption sets (§C.6):** the proof core has **no built-in arithmetic axioms** — identities like `x + 0 == x` live in the single auditable file `prelude/laws.craft`. Any theorem that transitively cites a prelude axiom, a `tested` lemma, an `assumed` lemma, or an unverified loop is reported `proved assuming: ...`, never plain `proved`.
- **Deterministic testing:** `by test(all())` (exhaustive up to 2^20 inputs), `by test(lo..hi)`, and `by test(sample(n))` (fixed-seed SplitMix64 testing boundary inputs `0`, `1`, `MAX` first).
- **Build gate (`--require=LEVEL`, E514):** orders tiers as `proved` > `tested`/`runtime` > `assumed`. The default gate is `--require=tested` (accepts `proved`, `tested`, `runtime`; rejects `assumed`, `open`, `failed` with **E514**). Use `--require=proved` for zero-assumption verified builds.
- **Requirements and satisfactions:** inside a `requirement`, theorems carry no mode (`theorem irreflexive(a: ref(T)) -> holds(!lt(a, a));`). Inside a `satisfy`, every inherited theorem must be explicitly discharged (`theorem irreflexive by test(all());` or `by proof` — never silently met).
- **Independent verification (`craft --judge`, E509):** emits a plain-text core file and runs `judge` — an independent, under-2000-line C99 checker sharing zero code with the compiler — to re-verify every proof term, termination argument, and assumption set. Any disagreement is **E509**.

## 10.5 Exercises

1. In `contracts.craft`, remove the `if b != 0` guard in `safe_ratio` and note how the call's status changes from `proved` to `runtime` (emitting a runtime trap).
2. Write a function `fn min_u32(a: u32, b: u32) -> u32` with `ensures((r) => r <= a && r <= b) by test(sample(10000))`.
3. Prove `theorem count_down_idempotent(n: u32) -> eq(u32, count_down(count_down(n)), 0)` using `count_down_zero` and `rewrite`.
4. Read [Chapter 10.1](ch10.1-laws-and-proofs.md) for a step-by-step walkthrough of `todo()`, `rewrite`, `absurd`, and troubleshooting proofs.

---
[← Chapter 9. Compile-Time Execution and Metaprogramming](ch09-metaprogramming.md) | [Index](index.md) | [Next: Chapter 10.1. A Programmer's Guide to Verified Software →](ch10.1-laws-and-proofs.md)
