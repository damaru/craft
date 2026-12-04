# SafeC Generics, Lifetimes on Structs, Operators, and Trait Objects

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/rules.md`, `spec/borrow-checker.md`, and `spec/type-inference.md`.

Related: `spec/language.md` (§4.3a, §4.3b, §6.7, §7.1, §9.8, Annex A), `spec/rules.md` (§B.3, §F.2 #7, §H.6), `spec/borrow-checker.md` (§10.2, §10.6), `spec/type-inference.md`.

---

## 1. Unified compile-time parameter syntax

Generic structs, enums, functions, and methods reuse SafeC's existing compile-time parameter syntax (`T: type`, `a: lifetime`, `const n: u64`) inside parentheses — no `<T>` angle brackets:

- **Generic structs and enums:**
  ```
  struct Pair(A: type, B: type) { pub first: A, pub second: B }
  enum Option(T: type) { None, Some(T) }
  ```
- **Monomorphised generic functions:**
  ```
  fn max(T: type, a: T, b: T) -> T where Ord(T) {
      if a > b { return a; }
      return b;
  }
  ```
  At call sites, `T: type` may be passed explicitly (`max(i32, 3, 7)`) or omitted when uniquely inferred from the value arguments (`max(3, 7)`, `spec/type-inference.md` §2).
- **Methods on generic types:** compile-time parameters are declared on the type name before the dot:
  ```
  pub fn List(T: type).push_front(self: ^List(T), val: T) { ... }
  ```
  Monomorphisation generates one concrete C99 `struct` / function per distinct tuple of concrete type arguments.

---

## 2. Lifetime parameters on `struct` and `enum`

A `struct` or `enum` may declare `a: lifetime` parameters and store `ref(a, T)` or `mut(a, T)` fields:

```
struct SliceIter(a: lifetime, T: type) {
    data: ref(a, []T),
    idx: u64,
}
```

- Every borrow field's lifetime must appear in the declaration's parameter list.
- `borrow-checker.md` §10.6 enforces that any instance of `SliceIter(a, T)` cannot outlive `a`.
- `struct` / `enum` values containing `ref`/`mut` fields are `Copy` only if they contain no `mut` and no `own` (`mut` is non-`Copy` to preserve exclusivity).

---

## 3. Type aliases and C-style `union`

- **Type alias:** `type Name = T;` (or `pub type Name(T: type) = ...;`) introduces a transparent alias for `T`; it is identical to `T` under §4.8 type equality.
- **C-style `union`:** `union U { f: f32, u: u32 }` lowers directly to a C99 `union`. Writing a field is safe (for `Copy` types); **reading** any field of an untagged `union` is allowed only inside `unsafe`. Untagged `union` fields may not contain `own(T)` and are excluded from proofs (`rules.md` §C.5).

---

## 4. Operator requirements (`rules.md` F.2 #7)

Binary and unary operators on constrained type parameters resolve through prelude requirements, using the same static dispatch rule (`rules.md` §H.4) as `Index*` (`language.md` §7.1):

| Operator(s) | Requirement | Operation |
|---|---|---|
| `+`, `-`, `*`, `/`, `%` | `Add(T)`, `Sub(T)`, `Mul(T)`, `Div(T)`, `Rem(T)` | `add`, `sub`, `mul`, `div`, `rem` |
| `==`, `!=` | `Eq(T)` | `eq(a: T, b: T) -> bool` |
| `<`, `<=`, `>`, `>=` | `Ord(T)` | `lt(a: T, b: T) -> bool` |

Primitive types receive compiler-provided satisfactions in the prelude only (`rules.md` §G.4.0). User types may satisfy these requirements in their declaring unit (`rules.md` §H.3).

---

## 5. Fat-pointer trait objects (`dyn_ref` / `dyn_own`)

For runtime polymorphism over a requirement `R(T)` without using `Dyn` (`spec/dyn.md`), SafeC provides two fat-pointer constructors:

- `dyn_ref(a, R)`: borrowed trait object, lowering to `{ const void *data; const R_Vtable *vtable; }`.
- `dyn_own(R)`: owned trait object, lowering to `{ void *data; const R_Vtable *vtable; }` (vtable includes a `drop` entry so scope-end drops release the underlying `own(T)`).
- **Object safety:** a requirement `R(T)` may be used in `dyn_ref`/`dyn_own` only if every operation takes `self: ref(T)` or `self: mut(T)` (or `self: own(T)` for `dyn_own`), has no extra `T: type` parameters, and does not return `T` by value.
- Coercion from `&x` to `dyn_ref(a, R)` (or `own(T)` to `dyn_own(R)`) is explicit or at a typed parameter/return boundary when `T` satisfies `R`.

---

## 6. Ownership builtin: `unbox`

To extract a non-`Copy` value `T` from an `own(T)` without violating `borrow-checker.md` §10.2 (no partial move through `*p`):

- `unbox(p: own(T)) -> T` moves the `T` out of the heap allocation, frees the heap shell (without dropping `T`), and transitions `p` to `Moved`.