# Proposal: Prevent Code-Size and CFG Blowup in Flag-Free `defer` Lowering

Status: **Adopted and implemented (Q79, Q86, E403, ISS-710), 2026-12-20** — M5 CFG enforcement and M6 shared cleanup-ladder lowering implemented (`test_lw_defer_ladder.c`).
Target phase: **M5 (`sir-borrowck` — Tier 2, order #8: ban forward `goto` over `defer`) + M6 (`emit-build` — Tier 3, order #11: C99 `goto` cleanup ladders)** — banning forward `goto` over `defer` in M5 eliminates conditional `defer` path-splitting ($2^k$) up front.
Amends: `spec/control-flow.md` §1; `spec/borrow-checker.md` §10.3, §10.12; `spec/language.md` §8.6.

---

## 1. Problem

`spec/control-flow.md` §1 and `spec/borrow-checker.md` §10.12 specify that `defer` bodies have **no runtime execution flags**: instead, the compiler virtually inlines every active `defer` body onto every reachable exit edge (`return`, `?`, `break`, `continue`, fall-through), splitting exit edges per path when `defer` execution is conditional.

This creates two concrete scaling traps in real systems code:

1. **Quadratic C99 code-size blowup ($O(\text{exits} \times \text{defers})$):**
   A function with 5 `defer` blocks and 15 `?` error-propagation sites (common in file/socket setup or parsers) duplicates the `defer` cleanup code up to $5 \times 15 = 75$ times in the emitted C99, bloating generated C, compile times, and instruction-cache footprint.
2. **Exponential path explosion ($2^k$) from forward `goto` over `defer` in `unsafe`:**
   `borrow-checker.md` §10.3 bans *backward* `goto` over a `defer`, but does **not** ban *forward* `goto` jumping over a `defer` to a later label in the same block. If a function has $k$ conditional forward `goto`s jumping over $k$ `defer`s, path-splitting without flags produces up to $2^k$ distinct exit-edge combinations in both the CFG and `judge`'s borrow certificate!

---

## 2. Design

Keep SafeC's **zero-runtime-flag** invariant and **exit-edge borrow checking** intact, while eliminating both the quadratic codegen blowup and the exponential `goto` blowup with two clean rules:

### 2.1 Ban Forward `goto` Over `defer` (Same Rule as `goto` Over Owned Locals)
In `spec/borrow-checker.md` §10.3 and `spec/language.md` §8.6:
- A `goto label;` inside `unsafe` may **not** jump *into* a block with active `defer`s, nor jump **forward past a `defer` statement to a label within the same enclosing block** (error **E006** / **E407**).
- A `goto label;` **may** still jump *out* of an inner block (running that block's `defer`s in LIFO order, identically to `break`).
- **Consequence:** Every CFG point in a function now has a **unique, statically determined LIFO stack of active `defer`s**! Conditional `defer` path-splitting ($2^k$) becomes mathematically impossible.

### 2.2 Lower Shared `defer` Cleanup Ladders via C99 `goto` Chains (Zero Runtime Flags!)
Because every exit edge within a block runs a **suffix** of the block's LIFO `defer` stack (the innermost `defer`s followed by outer `defer`s), the C99 lowering does **not** need to textually duplicate `defer` bodies at every `?` or `return`!

Instead, for any block with `defer`s $D_1, D_2, \dots, D_m$:
- **Borrow checking (Step 5):** Still checks each `defer` body on its exit edges (linear in the number of blocks, now that the active `defer` stack is unique per CFG point).
- **C99 lowering (Step 6):**
  - When a block has only 1 exit or trivial `defer`s, inline directly.
  - When a block has multiple exits sharing the same return target (e.g., multiple `?` sites returning `Err`), emit a **single shared LIFO cleanup ladder** using C99 labels and `goto` (the exact classic C `goto cleanup_3; ... cleanup_3: D3; cleanup_2: D2; cleanup_1: D1; return __sc_ret;` idiom!):
    - Each `?` or `return expr;` assigns `__sc_ret = expr; goto __sc_cleanup_k;` (where `k` is the exact active `defer` depth at that point!).
    - For `defer (e)`, the ladder checks `__sc_ret.tag == SC_TAG_ERR` (which already exists on the `Result` return value—zero extra flag!).
  - **Code size drops from $O(\text{exits} \times \text{defers})$ to $O(\text{exits} + \text{defers})$**, with **zero runtime execution flags** and **idiomatic, compact C99**.

---

## 3. Proposed Specification Changes

1. **`spec/borrow-checker.md` §10.3 & `spec/language.md` §8.6:** Prohibit forward `goto` that skips over a `defer` statement to a label in the same block (making the active `defer` stack unique at every CFG point).
2. **`spec/control-flow.md` §1:** Remove the "splitting exit edges per path when `defer` execution is conditional" clause (no longer possible) and document that C99 lowering may share LIFO cleanup ladders via C labels/`goto` while preserving exact LIFO execution order and zero runtime flags.
3. **`spec/borrow-checker.md` §10.12:** Note that because the active `defer` stack is unique per basic block, `judge` borrow certificates stay strictly linear in CFG size.

---

## 4. Example of Lowered C99

SafeC source:
```safec
fn setup(p1: str, p2: str, p3: str) -> Handle or IoErr {
    const a = open(p1)?;
    defer { close_a(a); }
    const b = open(p2)?;
    defer { close_b(b); }
    const c = open(p3)?;
    defer (e) { log_err(e); }
    return Ok(combine(a, b, c));
}
```

Lowered C99 (zero flags, $O(\text{exits} + \text{defers})$):
```c
    /* ... on ? after open(p2): */
    __sc_ret = sc_err(err);
    goto __sc_exit_1; /* runs close_a only */
    /* ... on ? after open(p3): */
    __sc_ret = sc_err(err);
    goto __sc_exit_2; /* runs close_b, then close_a */
    /* ... shared LIFO cleanup ladder: */
__sc_exit_3:
    if (__sc_ret.tag == SC_ERR) { log_err(&__sc_ret.err); }
__sc_exit_2:
    close_b(b);
__sc_exit_1:
    close_a(a);
    return __sc_ret;
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Only rejects contrived `unsafe` forward `goto` jumping over a `defer` in the same block (which was already an anti-pattern). All safe code is unaffected and compiles to smaller, faster C99.
- **Open Question:** When a block has both `break` (exiting a loop) and `return` (exiting the function) sharing inner `defer`s, two ladders (or inlining the small inner `defer` once per target) suffice; the spec should leave ladder-sharing as an implementation-quality guarantee while normatively banning forward `goto` over `defer`.
