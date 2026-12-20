# Proposal: Drop-Check Soundness for Generic `Drop` Types

Status: **Adopted and implemented (ISS-705, Q192/Q207, 2026-12-20)** — `pragma(may_dangle)` implemented in `sema/dropck.c`, `check/dropck.c`, and `.sci`.
Target phase: **M5 prerequisite (`sir-borrowck` — Tier 2, decide before M5 starts, order #6; `.sci` `may_dangle` mask in late M4)** — highest-priority soundness fix before M5 implements Q192 drop-liveness and `judge` borrow certificates.
Amends: `spec/borrow-checker.md` §10.4 (Q192), §10.12; `spec/generics.md` §4; `spec/language.md` §11.3, §15.2.

---

## 1. Problem

`spec/borrow-checker.md` §10.4 (Q192) defines which drops use a borrow as follows:

> the drop of a value whose type has a `Drop` satisfaction uses the lifetimes of that type's parameters, recursively through its fields and type arguments (a guard or an arena keeps its borrow live until it is dropped); **a borrow held as a plain element is a leaf and its container's drop does not use it, so dropping a `Vec(ref(a, T))` does not keep `a` live.**

This rule contains a **soundness hole** when combined with generic `Drop` types.

Consider a user-defined generic type whose `Drop` implementation reads through its type parameter `T` via a `where` bound:

```safec
requirement Inspect(T: type) {
    fn inspect(self: ref(T)) -> i32;
}

satisfy Inspect(ref(a, i32)) {
    const inspect = ...; // dereferences *self
}

struct Audit(T: type) where Inspect(T) {
    val: T,
}

satisfy (T: type) Drop(Audit(T)) where Inspect(T) {
    fn drop(self: ^Audit(T)) -> void {
        const _ = self.val.inspect(); // DEREFERENCES T ON DROP!
    }
}

fn uaf() -> void {
    var x: i32 = 42;
    var a: Audit(ref(_, i32)) = Audit { val: &x };
    // `x` is destroyed or mutated before `a` drops if `ref(_, i32)` is treated as a leaf!
}
```

In `Vec(ref(a, T))`, `Vec`'s `Drop` only calls `drop` on each element (which for `ref(a, T)` is a no-op) and frees the backing buffer; it never dereferences the `ref(a, T)` elements. In `Audit(ref(a, i32))`, `Audit`'s `Drop` *does* dereference `ref(a, i32)`.

Because Q192 treats "a borrow held as a plain element" as a leaf whose lifetime is ignored by its container's drop—without checking whether the container's `Drop` implementation actually inspects `T`—the borrow checker permits dangling references to be dereferenced inside `Drop.drop`.

---

## 2. Design Options

### Option A: Strict Dropck Without Escape Hatch
Every `Drop` type keeps **all** lifetimes appearing in its type arguments live until the container itself is dropped.
- **Pros:** Trivially sound; zero new syntax or annotations.
- **Cons:** Rejects idiomatic `Vec(ref(a, T))` / `Map(K, ref(a, V))` where `v` is declared before `x` and `v.push(&x)` borrows `x` in the same scope (exact reason Q192 tried to carve out `Vec(ref(a, T))`).

### Option B: Explicit `unsafe` `pragma(may_dangle(...))` on `Drop` Satisfactions (Rust-style)
By default, dropping a `Drop` type `C(T1, ..., Tn)` uses **all** lifetimes in every `Ti` (conservative and sound). A `Drop` satisfaction may opt out for specific type/lifetime parameters via an `unsafe` pragma:
```safec
pragma(may_dangle(T))
unsafe satisfy (T: type) Drop(Vec(T)) { ... }
```
- **Pros:** Sound by default; preserves ergonomics for `Vec`, `Map`, `own(T)`, and user arenas/collections; familiar to systems programmers.
- **Cons:** Adds an `unsafe` proof obligation on `Drop` authors (must not access `T` except to drop it, and cannot rely on `where` bounds on `T` inside `drop`).

### Option C: Compiler-Verified Non-Inspection (Safe Parametricity) — **Recommended**
Observe that SafeC already checks generic bodies at **definition site** (`spec/generics.md` §1) and forbids specialization (`spec/rules.md` §H.2). Therefore, the compiler *knows* from the signature of `satisfy Drop(C(T))` whether `Drop.drop` can possibly inspect `T`:
- If `satisfy (T: type) Drop(C(T))` has **no `where` bounds on `T`** (other than `Drop` itself, or no bounds at all), parametricity guarantees that safe code in `drop` can only move, drop, or ignore values of type `T`—it **cannot** dereference a `ref(a, U)` instantiated for `T`!
- The only way `drop` could inspect `T` without a bound is via `unsafe` (e.g., transmuting `T`) or via a `where` bound on `T` (like `Inspect(T)`).

Combining **automatic parametricity for safe, unconstrained `T`** with **`unsafe pragma(may_dangle(T))`** for containers whose `Drop` uses `unsafe` (like `Vec(T)` freeing raw pointer buffers):
1. Safe `satisfy Drop` with no bounds on `T` (and no `unsafe` block touching `T`) automatically permits `T` to dangle when `T` itself has no `Drop` satisfaction.
2. Any `satisfy Drop` that uses `unsafe` (such as `Vec(T)`, `Map(K, V)`) or has a `where` bound on `T` is **conservatively assumed to use all lifetimes in `T`** unless explicitly marked `unsafe satisfy` + `pragma(may_dangle(T))`.
3. A `pragma(may_dangle(T))` parameter **must not** appear in any `where` constraint of the `satisfy Drop` block (hard error **E505**), because calling a requirement method on a dangling `T` is always unsound.

---

## 3. Proposed Specification Changes

### 3.1 `spec/borrow-checker.md` §10.4 (Amends Q192)
Replace the Q192 sentence with:

> **Which drops use a borrow (Drop-Check Rule):**
> Dropping a value of type `X` uses a lifetime `a` (keeping all loans in `a` live at the drop point) if and only if:
> 1. `X` is a struct/enum/tuple/array with a field or element whose type `F` uses `a` on drop; OR
> 2. `X` has a `Drop` satisfaction `satisfy (...) Drop(C(args...))`, and `a` appears in:
>    - any lifetime argument `b` of `C` not marked `may_dangle(b)`; OR
>    - any type argument `Ti` of `C` that is **not** `may_dangle(Ti)`; OR
>    - any type argument `Ti` of `C` that *is* `may_dangle(Ti)` **and** `Ti` itself uses `a` on drop (recursively).
>
> A parameter `P` of `satisfy Drop` is `may_dangle` if and only if:
> - The `satisfy` is explicitly annotated with `pragma(may_dangle(P))` and declared `unsafe satisfy`; OR
> - `P` is a type parameter that appears in no `where` constraint of the `satisfy` and the `drop` body contains no `unsafe` block.
>
> **Built-in types:** `own(T)` treats `T` as `may_dangle(T)` (dropping `own(ref(a, U))` frees the box without dereferencing `ref(a, U)`). `ref(a, T)`, `mut(a, T)`, `slice`, `slice_mut`, `str(a)`, `dyn_ref`, `dyn_mut` have no `Drop` satisfaction and use no lifetimes on drop.

### 3.2 `spec/generics.md` §4 & `spec/language.md` §15.2
- Add `may_dangle` to the list of item pragmas (`spec/grammar.md` `pragma_name`).
- Reject `pragma(may_dangle(P))` on non-`unsafe` `satisfy Drop`, on non-`Drop` satisfactions, or on a parameter `P` referenced in the `satisfy`'s `where` clause (**E505**).
- Record `may_dangle` parameter indices in `.sci` for `Drop` satisfactions (`spec/modules-and-tooling.md` §2.1) so cross-unit drop-check is exact and modular.

### 3.3 `spec/borrow-checker.md` §10.12 (`judge` Certificates)
- Include the `may_dangle` bitmask of each `Drop` satisfaction in the core file header so `safec --judge` enforces the identical drop-check rule without inspecting `Drop` bodies.

---

## 4. Examples

```safec
// Sound: std/vec declares `pragma(may_dangle(T)) unsafe satisfy (T: type) Drop(Vec(T))`
fn ok_vec() -> void {
    var v = Vec.new();
    var x: i32 = 10;
    v.push(&x);
} // `x` drops, then `v` drops: allowed because `T = ref(a, i32)` is `may_dangle` and `ref` has no Drop.

// Now properly rejected (E017): Audit's Drop has `where Inspect(T)`, so `T` cannot dangle!
fn err_audit() -> void {
    var a: Option(Audit(ref(_, i32))) = None;
    var x: i32 = 10;
    a = Some(Audit { val: &x });
} // ERROR E017: `x` does not live long enough; `a`'s Drop uses `T`.
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** All existing valid uses of `Vec(ref(a, T))`, `Map(K, ref(a, V))`, and `own(ref(a, T))` continue to compile once `std/vec` and `std/map` add `pragma(may_dangle(...))` on their `unsafe satisfy Drop`. Only genuinely unsound generic `Drop` code is newly rejected.
- **Open Question:** Should `Arena` / `Scratch` also be checked against `may_dangle`? No—their lifetimes are lifetime parameters on `Scratch(a)` whose `Drop` *does* mutate the parent `Arena`, so `a` is never `may_dangle`.
