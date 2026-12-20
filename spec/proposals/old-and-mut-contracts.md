# Proposal: Make `old(x)` and `mut` Contracts Useful via Runtime Checks and Functional Modeling

Status: **Adopted and implemented (M7, 2026-12-20)**
Target phase: **M7 (`proofs` & `judge` — Tier 4, order #15)** — add `ensures ... by runtime` (`old(x)` stack snapshots) and SSA state-passing `by proof` for pure `mut` functions in M7.
Amends: `spec/rules.md` §B.2, §B.4, §C.5, §G.4.6; `spec/language.md` §8.5, §14.4.

---

## 1. Problem

`spec/rules.md` §B.4 and §G.4.6 permit `old(x)` inside `ensures` clauses on functions that take `mut` parameters of `Copy` types (e.g., `fn push_len(n: ^usize) -> void ensures((_) => *n == old(*n) + 1)`). However, two other rules make `old(x)` / `mut` contracts a dead end:

1. **Unprovable (`rules.md` §C.5):** `by proof` forbids functions that perform `mut` writes, so an `ensures` clause using `old(x)` can **never** be discharged `by proof`.
2. **Never checked at runtime (`rules.md` §G.4.6):** `ensures` clauses are never emitted as runtime checks (even in debug/contract-checking builds).

Thus, `old(x)` in `ensures` is currently limited strictly to `by test(...)` or `by assume(...)`—it cannot be proved statically *and* cannot catch bugs at runtime in production or debug runs.

---

## 2. Design

Provide a two-pronged solution that makes `mut` + `old(x)` contracts practical both for **runtime defense-in-depth** and for **static proofs**:

### 2.1 Support `by runtime` on `ensures` (with `old(x)` Snapshot Lowering)
Allow `ensures((r) => P) by runtime` (and optionally `--check-contracts=all` for debug/test builds):
- For every `old(expr)` appearing in an `ensures ... by runtime` clause, the compiler evaluates `expr` **once at function entry** (after `requires` checks succeed) and binds it to a hidden stack temporary `__sc_old_N` of the expression's `Copy` type.
- Before every `return` edge (before parameter/local drops, after computing the return value `r`), the compiler evaluates `P(r, __sc_old_N)` and traps (`trap: postcondition failed`) if false.
- Cost is **opt-in**: functions not using `by runtime` (and builds with `--check-contracts=runtime-only`, the default) emit zero extra code.
- This directly parallels `requires ... by runtime` and makes `old(x)` immediately valuable for systems invariants (e.g., buffer length invariants, state-machine transitions) with zero hidden heap allocation.

### 2.2 Enable Static `by proof` for Simple `mut` Functions via State-Passing Core Translation
In SafeC's borrow checker, a `mut(a, T)` parameter is **guaranteed unaliased** (exclusive ownership for the duration of the call). Therefore, a function whose *only* side effects are writes through its own `mut` parameters (no `unsafe`, no raw `ptr`, no globals, no interior mutability, no I/O, no `own`/`Drop` heap mutation) is **observationally pure**!

In the core representation (`rules.md` §D.3) used for `by proof`:
- A C.5-pure-except-`mut` function `fn f(x: ^A, y: B) -> R` translates to a pure state-passing core function:
  $$\text{core\_f} : (A, B) \to (R, A)$$
  where `old(*x)` is the input `A` and `*x` at return is the output `A'`.
- Re-assignments to local `var`s and writes to `*x` (or `x.field`) translate to pure functional record updates in SSA form.
- Because the borrow checker already guarantees that `mut` parameters never alias each other or any `ref` parameter, this state-passing translation is **100% sound** with zero aliasing complexity!

---

## 3. Proposed Specification Changes

### 3.1 `spec/rules.md` §B.2 & §G.4.6
- Permit `by runtime` on `ensures(...)` clauses (in addition to `by proof`, `by test`, `by assume`, `by check`).
- Specify `old(e)` lowering for `by runtime`: evaluated once at function entry into a stack temporary; evaluated at each `return` edge; traps with `trap: ensures failed` on `false`.
- Restrict `old(e)` to `Copy` types (unchanged from §G.4.6) so snapshotting never moves or allocates.

### 3.2 `spec/rules.md` §C.5 (Proof Purity)
- Expand C.5 proof-purity to allow writes to local `var`s and `mut` parameters of pure value types (no `unsafe`, `ptr`, `own`, `gc`, `Drop`, `union`, interior-mutable types, or globals), lowered via SSA state-passing `(in_muts..., args...) -> (ret, out_muts...)` into the core proof language.
- In `ensures((r) => P)` for such a function, `old(*p)` binds to the input value of `p` and `*p` binds to the output value of `p` in the core tuple.

---

## 4. Examples

```safec
// 1. Static proof on a mutating function (now valid via SSA state-passing!):
fn inc_in_place(x: ^u32) -> void
    requires(*x < 100)
    ensures((_) => *x == old(*x) + 1) by proof
{
    *x += 1;
}

// 2. Runtime-checked postcondition on a complex mutating function:
fn clamp_buf(buf: ^[]i32, lo: i32, hi: i32) -> usize
    requires(lo <= hi)
    ensures((changed) => changed <= buf.len()) by runtime
{
    var count: usize = 0;
    for i in 0..buf.len() {
        if buf[i] < lo { buf[i] = lo; count += 1; }
        else if buf[i] > hi { buf[i] = hi; count += 1; }
    }
    return count;
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Strictly expands what `ensures` and `old(x)` can do; all existing `by test` and `by assume` contracts remain valid.
- **Open Question:** Should `old(e)` allow calling a pure method on a `mut` parameter (e.g., `old(v.len())` where `v: ^Vec(T)`)? Yes—for `by runtime` and `by test`, evaluating `v.len()` at function entry produces a `Copy` `usize` snapshot with zero allocation and zero borrow conflict! Only `by proof` requires the body itself to be C.5-pure.
