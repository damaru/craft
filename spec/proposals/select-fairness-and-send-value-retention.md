# Proposal: Fair Ready-Arm Selection and Move-Safe `send` Retention in `select`

Status: **Adopted and implemented (2026-12-20)** — fair round-robin `sc_select`, `sc_select_biased`, and `select biased { ... }` implemented (`conc/ok_select_biased.sc`).
Target phase: **M9 (`concurrency` — Tier 5, order #19)** — implement fair `select` (+ `biased`) and place-preserving `ch.send(x)` directly when building M9's `select` lowering and runtime.
Amends: `spec/concurrency.md` §5.5; `spec/bindings.md` §2; `spec/grammar.md`.

---

## 1. Problem

`spec/concurrency.md` §5.5 currently has two sharp hazards in `select`:

1. **Starvation from source-order ready-arm selection:**
   When multiple channel arms in a `select` are simultaneously ready, the spec mandates choosing the **first ready arm in source order**. In any actor/worker loop:
   ```safec
   while running {
       select {
           msg = high_volume.recv() => { handle(msg); }
           cmd = control.recv() => { handle_cmd(cmd); }
           cancelled => { break; }
       }
   }
   ```
   If `high_volume` stays non-empty, `control` is **permanently starved**!
2. **Eager evaluation and silent dropping of unchosen `send(v)` values:**
   All `ch.send(v)` argument expressions are evaluated eagerly before waiting, and any `v` whose arm is *not* selected is **silently dropped** when `select` completes. For move-only values (`own(Packet)`, `String`, `Vec(u8)`), a retry loop or fallback arm cannot recover the unsent value—it is irreversibly destroyed!

---

## 2. Design

### 2.1 Fair Ready-Arm Selection (Default) + Explicit `biased` Opt-In
1. **Default (`select { ... }`):** When multiple channel arms are ready simultaneously, the runtime chooses among the ready channel arms **fairly** using a fast, lock-free per-task pseudo-random / rotating start index (e.g., per-task SplitMix64 or xorshift64* state stored in `sc_task_t`, zero syscalls, deterministic under a fixed seed for testing).
   - `cancelled` always takes priority over blocking (and is checked first when the task is already cancelled so cancellation is prompt, never starved).
   - `default` is chosen only when *no* channel arm is ready.
2. **Explicit priority (`select biased { ... }`):** For cases where the user genuinely *wants* source-order priority (e.g., always drain `shutdown` before `work`), provide an explicit contextual modifier `select biased { ... }` that polls ready arms strictly in source order.

### 2.2 Move-Safe `send` via Value-Borrowing / Binding Unsent Values (or Lazy `send` Evaluation)
To stop `select` from destroying move-only `send(v)` values when another arm wins:

- **Option 1 (Lazy `send` evaluation — Recommended for single-producer/simple arms):**
  Wait on channel **capacity readiness** first, and evaluate `v` *only* once that `send` arm is chosen?
  *Problem:* In multi-producer channels, capacity can be taken by another producer between readiness notification and `send`, requiring a reservation slot or retry.
- **Option 2 (Explicit `var` / place-based `send` or `Option` retention — Recommended):**
  Extend `ch.send(expr)` in `select` with **place-preserving semantics when the argument is a local variable `x`**:
  - Better yet, keep the runtime simple and zero-surprise:
    1. If `ch.send(v)`'s argument is a **mutable place** or `Option(T)`? No, that changes types.
    2. **Cleanest SafeC design:** Evaluate `v` into a stack temporary (as today) so the channel runtime can atomically transfer it into a reserved slot—*and* allow an optional **`else (unsent)`** or **return-on-unchosen**? Even simpler:
       - Make `select` **only consume `v` when its `send` arm is actually chosen**! How?
       - For any `ch.send(x)` arm in `select` where `x` is a local variable (or place): the runtime takes `&x` (a pointer to `x` on the stack) and **only moves `x` out** (via `memcpy` into the channel buffer) at the atomic moment the `send` arm actually wins!
       - In the borrow checker: `x` is **mutably borrowed** during the `select` wait; inside the winning `send` arm's body, `x` is `Moved`; inside **every other arm's body** (and after the `select` if another arm won), `x` remains `Owned` and untouched!
       - For non-place rvalue expressions `ch.send(make_pkt())`, evaluate into a hidden temporary and drop if unchosen (preserving existing behavior for rvalues), while emitting a lint/note if a move-only rvalue is passed directly to `send` in `select`.

Let's verify: does keeping `x` `Owned` on non-winning arms require a drop flag after `select`?
- Look at the CFG join after `select`:
  - Winning `send` arm exits with `x` in state `Moved`.
  - Other arms exit with `x` in state `Owned`.
  - Under Q82 (static edge drops), if `x` is **used inside the other arm** (e.g., `timeout(5s) => { retry(x); }` or `cancelled => { save_for_later(x); }`), `x` is moved/consumed there, so **all** arms join with `x = Moved` (zero drop flags!).
  - If another arm does *not* use `x`, Q82 inserts a static drop of `x` on that arm's exit edge—exact same behavior as today, still **zero drop flags**!

That fits SafeC's zero-drop-flag borrow checker like a glove!

---

## 3. Proposed Specification Changes

1. **`spec/concurrency.md` §5.5:**
   - Change default `select` ready-arm selection from source order to **fair pseudo-random/rotating selection** among ready channel arms (with `cancelled` prioritized when cancelled).
   - Add `select biased { ... }` for explicit source-order priority.
   - Change `ch.send(local_var)` in `select` to **move `local_var` only on the winning `send` arm**, leaving `local_var` `Owned` inside all other arms (and applying normal Q82 static edge drops at the `select` join if unused in those arms).
2. **`spec/grammar.md` (`select_expr`):** Allow optional contextual keyword `biased` after `select`.
3. **`spec/bindings.md` §2:** Add a 64-bit per-task PRNG state field inside `sc_task_t` (initialized deterministically from task ID / seed) for `sc_select` fair arm ordering.

---

## 4. Examples

```safec
// 1. Fair by default (no starvation); `pkt` is NOT lost on timeout or cancellation!
var pkt: own(Packet) = make_packet();
select {
    out_ch.send(pkt) => {
        // `pkt` is Moved here.
    }
    timeout(1s) => {
        // `pkt` is STILL Owned here! Can log, requeue, or return it!
        dead_letter(pkt);
    }
    cancelled => {
        dead_letter(pkt);
    }
}

// 2. Explicit priority when genuinely wanted:
select biased {
    _ = shutdown.recv() => { return; }
    job = work.recv() => { process(job); }
    cancelled => { return; }
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Code relying on source-order priority in `select` adds `biased`. Code using `ch.send(x)` in `select` strictly gains the ability to recover `x` on non-winning arms with zero runtime overhead and zero drop flags.
- **Open Question:** Should `safec test` seed the per-task `select` PRNG deterministically (e.g., from `--test-seed`) so concurrency tests are reproducible? Recommendation: yes, default fixed seed in `safec test`, overridable via `--test-seed=N`.
