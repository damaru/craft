# Proposal: Restore Definition-Site Checking for Generic `union` Declarations

Status: **Adopted and implemented (ISS-682, M4, 2026-12-20)** — `Plain(T)` requirement implemented in `prelude/core.sc`, `sema/req_builtin.c`, and `sema/decl_rules.c`.
Target phase: **M4 (`generics-requirements` — Tier 1, pick up now, order #2)** — add structural `Plain(T)` alongside M4's marker requirements (`Copy`, `Zeroable`, `Send`, `Sync`) to avoid implementing an instantiation-time union check.
Amends: `spec/generics.md` §3, §4; `spec/language.md` §4.3a, §13.1; `spec/rules.md` §H.

---

## 1. Problem

SafeC promises **definition-site checking** for generics (Q99, `spec/generics.md` §1): if a generic declaration type-checks at its definition, every valid instantiation of it succeeds without C++-style instantiation-time errors.

Generic `union` declarations currently **break this promise** (`spec/generics.md` §3):
```safec
union Raw(T: type) where Copy(T) {
    val: T,
    bytes: [8]u8,
}
```
This declaration passes definition-site checking, yet instantiating `Raw(ref(a, i32))`, `Raw(gc(Node))`, or `Raw(dyn_ref(a, Area))` **fails at instantiation time with E505**—because `union` fields forbid borrows (`ref`, `str`, `[]T`, `dyn_ref`) and GC-carrying types (`gc(T)`), even though all of those types satisfy `Copy(T)`!

There is currently no requirement in SafeC that expresses "a plain value type with no borrows, no GC pointers, and no `Drop`"—which is also the exact bound needed for generic `Arena.alloc` (currently forced to require `Copy(T)`, blocking `Cell(i32)` and `JmpBuf`) and generic `union` fields.

---

## 2. Design

Introduce a **compiler-known structural prelude requirement `PlainData(T)`** (or `Pod(T)` / `UnionSafe(T)` — recommended name: **`Plain(T)`** or **`BitCopy(T)`**; let's use **`Plain(T)`** as concise, clear, and distinct from `Copy` and `Zeroable`):

### 2.1 Definition of `Plain(T)`
`Plain(T)` is a compiler-known marker requirement (like `Copy(T)`, `Zeroable(T)`, `Send(T)`, `Sync(T)`) satisfied structurally if and only if `T` is:
1. `Copy(T)` (no `Drop`, no `own(T)`, no `mut`, no move-only closures), AND
2. Contains **no lifetimes / borrows** (`ref(a, U)`, `[]U`, `str(a)`, `dyn_ref(a, R)`, `Held(a, U)`), AND
3. Contains **no GC handles** (`gc(U)`, `Dyn`, or types transitively containing them).

Equivalently: `Plain(T)` is the exact set of types that are **plain inert bytes/pointers** (`i*`, `u*`, `f*`, `bool`, `char`, `ptr(U)`, `ptr const U`, function pointers, arrays/tuples/structs/enums/unions of `Plain` types)—the exact set of types legal as `union` fields!

### 2.2 Definition-Site Checking for Generic `union`
In `spec/generics.md` §3:
- Every field type `F` of a `union U(T: type, ...)` must be provably `Plain(F)` **at the definition site** (using `U`'s `where` bounds).
- Therefore:
  ```safec
  union Raw(T: type) where Plain(T) {
      val: T,
      bytes: [8]u8,
  }
  ```
  - Declaring `union Raw(T: type) where Copy(T)` is now rejected **at the definition site** (E505: *"union field type `T` requires `Plain(T)`; `Copy(T)` allows borrows and `gc` handles"*).
  - Once `Raw(T)` declares `where Plain(T)`, **every valid instantiation of `Raw(T)` is guaranteed to succeed**—restoring SafeC's Q99 definition-site checking invariant 100%!

### 2.3 Bonus: Clean `NoDrop(T)` / `NoGc(T)`?
Note that `Plain(T)` is sufficient for `union` and for raw-byte FFI/serialization (`mem.to_bytes`, etc.). For `Arena.alloc(T)` (which allows `Cell(i32)` and `ref(a, U)` as long as `T` has no `Drop` and no `gc`), `Plain(T)` is slightly stricter than needed; `Arena` can keep its existing rule or optionally add a structural `NoDrop(T)` bound in a separate proposal if generic arena allocation of `Cell(T)` proves important.

---

## 3. Proposed Specification Changes

1. **`spec/language.md` §4.3a & §13.1:** Add compiler-known structural marker requirement `Plain(T: type)` to the prelude (alongside `Copy`, `Zeroable`, `Send`, `Sync`).
2. **`spec/generics.md` §3:** Replace the instantiation-time `union` field check with a **definition-site** requirement that every field type `F` of a `union` satisfies `Plain(F)` under the `union`'s `where` bounds.
3. **`spec/rules.md` §H:** List `Plain` as a compiler-derived structural requirement (cannot be manually satisfied with `satisfy`).

---

## 4. Examples

```safec
// Definition-site checked! No instantiation-time E505 surprises:
pub union Pun(T: type) where Plain(T) {
    val: T,
    raw: u64,
}

const a: Pun(f64) = Pun { val: 3.14 };         // OK: f64 is Plain
const b: Pun(ref(_, i32)) = ...;               // E505 at the type argument: ref(_, i32) is not Plain
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Generic unions currently using `where Copy(T)` update their bound to `where Plain(T)`. Non-generic unions are completely unaffected (every concrete field type is checked for `Plain` just as before).
- **Open Question:** Is `Plain` or `Pod` the better name? `Plain` avoids C++'s historically overloaded/deprecated `POD` terminology while remaining short and intuitive (`where Plain(T)`).
