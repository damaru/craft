# Proposal: Targeted Ergonomics for Constant-Index Disjoint Borrows and Destructuring Moves Without Drop Flags

Status: **Adopted and applied (ISS-706, SI-065), 2026-12-16**: normative in `spec/borrow-checker.md` §10.1, §10.2, §10.4, §10.7, §10.12, `spec/language.md` §4.3a, §6.1 and `spec/grammar.md` §2.6, §2.7; the constant-index place model, destructuring moves and the E002 note are M5 borrow-checker work.
Target phase: **M5 (`sir-borrowck` — Tier 2, order #7)** — build constant-index places `a[K]` and atomic whole-struct destructuring moves directly into M5's SIR place model and borrow checker.
Amends: `spec/borrow-checker.md` §10.1, §10.2, §10.4, §10.7, §10.12; `spec/language.md` §4.3a (structs, not §4.3b), §6.1; `spec/grammar.md` §2.6, §2.7.

---

## 1. Problem

SafeC's strict zero-hidden-runtime-state rules in `spec/borrow-checker.md` create three recurring ergonomic cliffs in everyday systems code:

1. **Coarse `[*]` array projection (`borrow-checker.md` §10.1):**
   All array/slice index places collapse to `a[*]`. Borrowing two statically distinct constant indices simultaneously (`swap(^a[0], ^a[1])` or `const p = ^a[0]; const q = ^a[1];`) is rejected with **E001**, forcing `unsafe` or slice-splitting boilerplate even when the indices are compile-time constants `0 != 1`.
2. **No partial moves out of structs (`borrow-checker.md` §10.2, Q36/Q42):**
   Moving a field out of a struct (`const buf = req.body;`) is **E002**, forcing users to wrap fields in `Option(own(T))` + `take(^req.body)` even when the entire struct is about to be consumed and never used again.
3. **Static edge drops on conditional moves (`borrow-checker.md` §10.7, Q82):**
   In `if cond { consume(x); }`, the compiler inserts a static drop of `x` on the `else` edge and marks `x` as `Moved` after the join. While this preserves zero drop flags, users often get surprised when `x` is silently dropped on the `else` branch (only a `note`-level `implicit_drop` lint) rather than kept alive, or have no clean way to write a one-shot consume in a loop without `Option(T)`.

---

## 2. Design (Preserving Zero Drop Flags!)

We can solve (1) and (2) cleanly with **zero runtime drop flags** and **zero hidden state**, while making (3) clearer and more ergonomic:

### 2.1 Constant-Index Disjoint Places (`a[K]`) for Fixed-Size Arrays `[N]T`
Extend place paths (`borrow-checker.md` §10.1) so that indexing a fixed-size array `[N]T` by a **compile-time constant integer literal or `const` expression `K`** (already bounds-checked statically at compile time!) forms the precise place `a[K]` rather than collapsing to `a[*]`:
- `a[K1]` and `a[K2]` are **disjoint** whenever `K1 != K2` (both compile-time constants).
- `a[K]` and `a[*]` (dynamic index) **conflict** (overlap).
- `a[K1].x` and `a[K2].x` are disjoint when `K1 != K2`; `a[*].x` and `a[*].y` remain disjoint when `x != y`.
- Bounds check: `K < N` is already checked at compile time for `[N]T`; no runtime bounds check or runtime state is added.
- `judge` certificates (`borrow-checker.md` §10.12) represent `a[K]` directly as a constant-index place segment `(idx-const K)`—trivial linear-time disjointness check.

### 2.2 Whole-Struct Destructuring Moves (No Partial-Move State!)
Instead of introducing per-field drop flags (which would violate SafeC's zero-drop-flag invariant), allow **whole-struct destructuring `const`/`var` bindings** to consume an owned non-`Drop` struct into its individual field bindings in **one atomic move**:

```safec
struct Request {
    header: own(Header),
    body: own(Buf),
}

fn handle(req: Request) -> own(Buf) {
    const Request { header, body } = req; // Atomic whole-struct move!
    // `req` is now Moved as a whole; `header` and `body` are independent Owned locals!
    log_header(&header);
    return body; // `header` drops normally at block exit; zero drop flags!
}
```

**Rules for destructuring moves:**
- Permitted on any `struct` (with all fields accessible in the current unit) that does **not** have a custom `Drop` satisfaction (just as in Rust, you cannot destructure out of a `Drop` type without running its `drop`).
- Consumes the source struct atomically (`State[req] = Moved`) and introduces each bound field as a fresh `Owned` local (or drops `_`-ignored fields immediately at the destructuring statement).
- Zero drop flags, zero partial-move tracking in the CFG, and completely compatible with `judge`.

### 2.3 Clearer Conditional-Move Diagnostics & `Option.take` Ergonomics
Keep Q82's zero-drop-flag static edge-drop rule (it is one of SafeC's defining systems invariants), but:
- When a user subsequently attempts to use a variable `x` that was statically dropped by a conditional join (`if c { consume(x); } use(x);`), emit a **targeted E002 note** pointing directly to the `if` join where `x` was implicitly dropped on the untaken branch, and suggest `var opt = Some(x);` + `opt.take()` if conditional lifetime extension is intended.

---

## 3. Proposed Specification Changes

1. **`spec/borrow-checker.md` §10.1 & §10.12:** Add constant-index place segment `p[K]` for `[N]T` (disjoint from `p[J]` when `K != J`, overlapping with `p[*]`).
2. **`spec/language.md` §6.1 & `spec/grammar.md` (`let_stmt` / `binder`):** Extend `binder` to support irrefutable struct patterns `Path { f1, f2: b2, .. }` (matching `match` patterns).
3. **`spec/borrow-checker.md` §10.2:** Document whole-struct destructuring move on non-`Drop` structs (atomic move of source, per-field fresh locals, immediate drop of `_` / `..` omitted owned fields).
4. **`spec/borrow-checker.md` §10.7:** Add normative diagnostic note on E002 when the move originated from an implicit join-edge drop.

---

## 4. Examples

```safec
// 1. Constant-index disjoint borrows on [N]T:
fn swap_ends(a: ^[4]i32) -> void {
    swap(^a[0], ^a[3]); // OK: a[0] and a[3] are statically disjoint!
}

// 2. Whole-struct destructuring move (zero drop flags):
fn take_body(req: Request) -> own(Buf) {
    const Request { header: _, body } = req; // `header` dropped here, `body` moved out!
    return body;
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Strictly additive—every previously accepted program remains valid, and two major sources of `Option`/`unsafe` boilerplate disappear without introducing a single drop flag.
- **Open Question:** Should `a[K]` disjointness also apply to slices `[]T` / `slice_mut` when `K1 != K2` are compile-time constants? Recommendation: yes for disjointness (two distinct constant indices `0` and `1` into the same slice can never alias the same element!), while keeping the runtime bounds check `K < a.len()`.
