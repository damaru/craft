# Proposal: Generalize `decreases(e)` Loop Termination Verification

Status: **Adopted and implemented (M7, 2026-12-20)**
Target phase: **M7 (`proofs` & `judge` — Tier 4, order #14)** — implement the 5 general C.3a inequality rules directly in M7 instead of building the 3-pattern prototype first.
Amends: `spec/rules.md` §C.4, §C.3a, §D.3.

---

## 1. Problem

`spec/rules.md` §C.4 currently verifies `decreases(e)` on `while` and C-`for` loops using only **three hardcoded syntactic patterns**:
1. `v = v - 1` (with `decreases(v)`)
2. `i = i + 1` (with `decreases(n - i)`)
3. `v = v / k` (with constant `k > 1`, `decreases(v)`)

Any loop outside these three rigid shapes silently falls back to emitting an unverified `termination of f` obligation (`assumed`), which **fails the default `--require=tested` build gate** (`rules.md` §C.6)!

Common, completely standard systems loops that fail today:
- **Binary search:** `while lo < hi decreases(hi - lo) { const mid = lo + (hi - lo) / 2; if a[mid] < x { lo = mid + 1; } else { hi = mid; } }`
- **Stride-k loops:** `while i < n decreases(n - i) { i += 2; }` or `i += step` (where `step > 0`)
- **Two-pointer / converging loops:** `while lo < hi decreases(hi - lo) { lo += 1; hi -= 1; }`
- **Bit-shift loops:** `while x > 0 decreases(x) { x >>= 1; }`
- **Lexicographic / tuple measures:** nested state machines or Euclid's GCD (`decreases(b)` where `b` becomes `a % b`).

---

## 2. Design

Replace the 3-pattern syntactic matcher in `rules.md` §C.4 with a **small, general, fuel-free measure-decrease obligation** backed by the existing C.3a structural fact judgment (`G |- e ==> true`) and optional explicit proof/witness discharge:

### 2.1 General Semantic Rule for `decreases(m)`
For any `while cond decreases(m) { body }` or `for (init; cond; step) decreases(m) { body }`, where `m` is an unsigned integer expression (or a tuple of unsigned integer expressions compared lexicographically, `(m1, m2)`):

1. Let `m_0 = m` evaluated in the loop-entry fact context `G_0 = G ∪ { cond == true }` (using fresh SSA names for loop-mutated variables).
2. Let `m_1 = m` evaluated at every back-edge of the loop (end of `body` / after `step`, and every `continue` targeting this loop) in the path's C.3a fact context `G_1`.
3. The loop's termination is **verified** if on every back-edge path:
   $$G_1 \vdash (m_1 < m_0) \Longrightarrow \text{true}$$
   (and for signed integer `m`, additionally $G_0 \vdash (m_0 \ge 0) \Longrightarrow \text{true}$ and $G_1 \vdash (m_1 \ge 0) \Longrightarrow \text{true}$).

### 2.2 Extending C.3a with Linear-Inequality & Division/Shift Monotonicity Rules
Add 5 tiny, decidable, fuel-free inference rules to C.3a (`G |- e ==> true`, ~100 LOC in both compiler and `judge`):
1. **Strict step subtraction:** `a > 0 && d > 0 && d <= a` $\Rightarrow$ `a - d < a` (covers `v -= k`, `v -= step`, `v = v - 1`).
2. **Bounded step addition:** `i < n && d > 0` $\Rightarrow$ `(n - min(n, i + d)) < (n - i)` and when `i + d <= n` (no wrap), `n - (i + d) < n - i` (covers `i += 1`, `i += 2`, `i += step`, binary search `lo = mid + 1`).
3. **Upper-bound shrink:** `lo < mid && mid < hi` $\Rightarrow$ `mid - lo < hi - lo` and `hi - (mid + 1) < hi - lo` (covers binary search both branches and two-pointer convergence).
4. **Division & right-shift shrink:** `x > 0 && k > 1` $\Rightarrow$ `x / k < x`; `x > 0 && s > 0` $\Rightarrow$ `(x >> s) < x`.
5. **Modulo shrink:** `b > 0` $\Rightarrow$ `(a % b) < b` (covers Euclid's GCD `while b > 0 decreases(b) { const r = a % b; a = b; b = r; }`).

### 2.3 Explicit Proof Escape Hatch for Complex Measures
If C.3a cannot discharge `m_1 < m_0` automatically (e.g., non-linear or data-dependent measures), allow attaching a proof or discharge directly to `decreases`:
```safec
while cond decreases(m) by proof(my_step_lemma) { ... }
// or explicitly opt into an assumption:
while cond decreases(m) by assume("converges by Newton's method") { ... }
```
This eliminates *silent* fallbacks to `termination of f` when a user explicitly wrote `decreases(m)`: if a user writes `decreases(m)` without `by assume(...)` and the checker cannot verify it, report a clear diagnostic explaining which back-edge failed to prove `m_1 < m_0` rather than silently downgrading the whole function to `assumed`.

---

## 3. Proposed Specification Changes

### 3.1 `spec/rules.md` §C.4
- Replace the 3-pattern rule with the general back-edge strict-decrease rule (`G_1 |- m_1 < m_0 ==> true`) over unsigned integers, non-negative signed integers, and lexicographic tuples `(m1, m2, ...)`.
- Allow optional `by discharge` on `decreases(m)` (`by proof(...)`, `by assume("...")`).
- Clarify: omitting `decreases` on a `while`/C-`for` loop still records `termination of f` (`assumed`, as decided previously); writing `decreases(m)` without `by assume` requires verification (error **E514** if unverified, with the failing back-edge span).

### 3.2 `spec/rules.md` §C.3a & §D.3
- Add the 5 fuel-free monotonicity rules (step subtraction, bounded addition, interval shrink, div/shift shrink, modulo shrink) to both C.3a and `safec --judge`'s `requires`/termination certificate verifier.

---

## 4. Examples

```safec
// Binary search — now verified automatically!
fn bsearch(a: []i32, target: i32) -> Option(usize) {
    var lo: usize = 0;
    var hi: usize = a.len();
    while lo < hi decreases(hi - lo) {
        const mid = lo + (hi - lo) / 2;
        if a[mid] < target {
            lo = mid + 1;   // G1 knows lo <= mid < hi -> hi - (mid + 1) < hi - lo
        } else if a[mid] > target {
            hi = mid;       // G1 knows lo <= mid < hi -> mid - lo < hi - lo
        } else {
            return Some(mid);
        }
    }
    return None;
}

// Euclid's GCD — now verified automatically!
fn gcd(var a: u64, var b: u64) -> u64 {
    while b > 0 decreases(b) {
        const r = a % b;    // G1 knows b > 0 -> r < b
        a = b;
        b = r;
    }
    return a;
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** All loops verified by the existing 3 patterns remain verified. Loops that previously wrote `decreases(e)` and silently degraded to `assumed` now either verify cleanly or surface an actionable error instead of failing mysteriously at `--require=tested`.
- **Open Question:** Should `for x in lo..hi` (range-for) continue to be unconditionally terminating without `decreases`? Yes—the range bounds are evaluated once before the loop and advance monotonically by 1.
