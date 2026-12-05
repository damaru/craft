# Review of `spec/generics.md` (uncommitted changes, +50/−14)

Status: **Applied (2026-12-05).** A1–A3 → Q135; A4–A8 → Q136 (user decisions: generic unions defined; `ptr(T)` and function pointers have no `PartialEq`); A9 already settled by Q116 (language.md §15.2 is the one code table); A10 (Dyn and `dyn_*` coexist), B1–B8, C1–C3 applied in generics.md, dyn.md, rules.md and borrow-checker.md.

Scope: the working-tree diff against `ee0f9dc`. Cross-references were checked against `spec/language.md`, `spec/rules.md`, `spec/borrow-checker.md`, `spec/concurrency.md`, `spec/type-inference.md`, `spec/dyn.md` and `spec/errors.md`.

Most cross-references are valid. The law block in §4 matches `rules.md` §B.3. The problems below are grouped by section, most important first.

---

## A. Contradictions and gaps

### A1. §5 object-safety rules contradict each other
**Problem.** The Object safety bullet requires that every operation's receiver be one the object's mode can supply. The next sentence says forming an object is allowed when some operations are not callable through its mode. Both can't hold.

**Recommendation.** Replace the bullet with:

> - **Object safety:** a requirement `R(T)` may be used in a trait object only if, in every operation, `T` appears only as the receiver (`self: ref(T)`, `self: mut(T)` or `self: own(T)`). No other parameter and no result may mention `T`, and the operation has no compile-time parameters of its own. So `PartialEq` (`equals(a: T, b: T)`) is not object-safe. Each call is checked against the object's mode:
>   - through `dyn_ref(a, R)`, only `self: ref(T)` operations may be called;
>   - through `dyn_mut(a, R)`, `self: ref(T)` and `self: mut(T)` operations;
>   - through `dyn_own(R)`, `self: ref(T)`, `self: mut(T)` (when the binding is `var`), and `self: own(T)`, which consumes the object; the vtable's `drop` entry is then not run.
>
>   Forming an object is allowed even when its mode can't call some of the operations. Calling one of them is E003.

This matches Q54 and states that a consuming call skips the vtable `drop`, which is otherwise implicit.

### A2. §5 object-safety does not cover `T` outside the receiver
**Problem.** "No extra `T: type` parameters and does not return `T` by value" still allows `fn equals(a: T, b: T)`. The second `T` cannot be supplied through an erased object.

**Recommendation.** Covered by the A1 wording: `T` may appear only in the receiver position.

### A3. `dyn_own(R)` has no lifetime, so it can hide borrows
**Problem.** `own(SliceIter(a, u8))` could be coerced to `dyn_own(Iter)` and outlive `a`. `borrow-checker.md` §10.6 does not cover this. The gap existed before this change, but the rewrite of §5 is the place to close it.

**Recommendation (preferred).** Use the existing `+` bound syntax:

> - **Lifetimes:** a `dyn_own(R)` payload must hold no borrow: `own(T)` coerces to `dyn_own(R)` only when every lifetime in `T` is `static`. A payload that holds borrows is written with a lifetime bound, `dyn_own(R + a)`. That object may not outlive `a`, and coercion to it requires every lifetime in `T` to outlive `a`. For `dyn_ref(a, R)` and `dyn_mut(a, R)`, the implied bound of `ref(a, T)` already requires `T`'s lifetimes to outlive `a` (`borrow-checker.md` §10.6).

Add one line to `borrow-checker.md` §10.6 saying `dyn_own(R + a)` is covariant in `a`.

**Alternative.** `dyn_own(a, R)`. It is more explicit but changes every existing use.

**Decision needed:** `+ a` bound or `dyn_own(a, R)`.

### A4. §3 contradicts `language.md` §11 (line 844)
**Problem.** §3 bans GC-carrying types as union fields. `language.md:844` still allows storing a `gc(U)` "in a `union`" inside `unsafe`.

**Recommendation.** Keep the stricter §3 rule, since a union has no tag and the collector cannot tell which field holds a pointer. Change `language.md:844` from "(behind a `ptr(T)`, in C-owned memory, in a `union`)" to "(behind a `ptr(T)` or in C-owned memory; a `union` field may not hold one, `spec/generics.md` §3)".

### A5. Generic unions are referenced but not defined
**Problem.** The linkage bullet in §1 mentions a generic `struct`, `enum` or `union`. §1 defines only structs and enums, and §3 gives no parameter syntax for `union`.

**Recommendation (preferred).** Remove "or `union`" from the linkage bullet. Generic unions are not used anywhere in the spec.

**Alternative.** Define `union U(T: type) { ... }` in §3, with `T` constrained by `where Copy(T)` and free of lifetimes.

**Decision needed:** remove or define generic unions.

### A6. Plain-enum prelude satisfactions conflict with the placement rules
**Problem.** Plain enums are user types. §4 says the prelude satisfies `PartialEq` and `Eq` for them. That conflicts with "primitive types only in the prelude" (G.4.0) and with the orphan rule (H.3). It is also unclear whether a user may write `satisfy PartialEq(E)` for an enum.

**Recommendation.** Replace the list in §4 with:

> the prelude satisfies `PartialEq` and `Eq` for the integer types, `bool` and `char`, and the compiler provides them for every plain enum, as it provides `Copy`. User code may not write `satisfy PartialEq(E)` or `satisfy Eq(E)` for a plain enum (E506, overlapping the compiler-provided one).

### A7. `ptr(T)` and function pointers: unclear whether they satisfy `PartialEq`
**Problem.** `language.md` §7.1 gives `ptr(T)` and capture-free function values a built-in `==`. This list in §4 omits them. If that is deliberate, the text should say so.

**Recommendation.** Add:

> `ptr(T)` and capture-free function values have a built-in `==` but no `PartialEq` satisfaction, so a generic `where PartialEq(T)` rejects them. Their equality depends on addresses and, for instantiations, on the translation unit (§1, Q71).

**Alternative.** Allow `PartialEq` but not `Eq` for them.

**Decision needed:** keep `ptr` and function pointers out of `PartialEq`, or allow them.

### A8. Float `max`/`min` NaN behaviour is unspecified
**Problem.** `f64.max`, `f64.total_lt` and the `f32` versions are named in §4 and in Q94, but nothing defines NaN handling.

**Recommendation.** Add to §4:

> `f64.max(a, b)` and `f64.min(a, b)` return the other operand when one is NaN, and NaN when both are (IEEE 754-2008 `maxNum`/`minNum`). `f64.total_lt(a, b)` is the IEEE 754 totalOrder predicate (`-NaN < -inf < … < -0 < +0 < … < +inf < +NaN`). The `f32` versions are the same.

### A9. Error codes are never defined
**Problem.** `errors.md` contains no `E###` entries. generics.md uses E003, E500, E505, E506 and E512, and `language.md` and `rules.md` use many more. The codes are referenced but never registered.

**Recommendation.** Add a code table to `errors.md` (code, meaning, the section that raises it). Alternatively, state in generics.md which file is authoritative for codes. This spans the whole spec, not just this file.

### A10. `dyn.md` does not mention the `dyn_*` forms
**Problem.** §5 introduces `dyn_ref`, `dyn_mut` and `dyn_own` as trait objects. `dyn.md` documents only `Dyn`. The two mechanisms are never related.

**Recommendation.** Have `dyn.md` state whether `Dyn` and `dyn_*` coexist or replace each other, or have generics.md §5 say which one to use for what.

---

## B. Wording and precision

### B1. §5 Reborrowing and Coercion
Coverage of `&d` and `^d` on `dyn_mut` and `dyn_own` is correct by reference to `language.md` §7.2, but the text should cite §7.2 at each place it applies.

### B2. §2 Variance is stated too broadly
**Problem.** "A parameter used under `mut` … is invariant" is too broad. `mut(a, T)` is covariant in `a` (`borrow-checker.md` §10.6). Only the pointee `T` is invariant.

**Recommendation.** Replace with:

> A parameter is invariant when it appears in the pointee of `mut`, `slice_mut` or `dyn_mut`, under `ptr`, in an interior-mutability type, or in both a parameter and a result position of a function-typed field. The lifetime argument of `mut(a, …)` itself stays covariant.

### B3. §2 Copy bullet covers only generic instances, and omits `Drop`
**Recommendation.** Start it: "A `struct` / `enum` instance, generic or not, is `Copy` exactly when it has no `Drop` satisfaction and all its fields are …".

### B4. §3 "Writing a field is safe (for `Copy` types)" is redundant
Every allowed field type is `Copy`, so the qualifier adds nothing. Use: "Writing any field is safe; **reading** any field is allowed only inside `unsafe`."

### B5. §2 elision of `SliceIter(_, T)` in `self`
The claim that "an elided lifetime in `self: ref(SliceIter(_, T))` is a fresh parameter" is not checked against `borrow-checker.md` §10.6. Confirm it there, or cite the paragraph.

### B6. §1 Q99 bullet is out of place
The "only generics mechanism" statement applies to the whole section, but sits between the function and method bullets. Move it to be the opening paragraph of §1.

### B7. §1 linkage bullet: "The reported code size may then differ" is unclear
Delete it, or say what reports the size.

### B8. §1 linkage bullet: "Within one unit they compare equal" conflicts with A7
If `ptr` and function pointers have no `PartialEq`, the linkage bullet's statement about equality needs cross-referencing.

---

## C. Cross-document issues

### C1. `rules.md:115` is wrong about NaN
The note says `irreflexive` and `le_total` are false for NaN. `lt(NaN, NaN)` is false, so `!lt(a, a)` holds and `irreflexive` is **true** for NaN. Only `le_total` fails. Fix to: "because `le_total` is false when an operand is NaN" (drop `irreflexive`). `generics.md` §4 already says this correctly.

### C2. Header is stale
- Date: 2026-12-04 → 2026-12-05.
- Related line omits `spec/concurrency.md` §3 and `language.md` §6.8, §7.2, and `rules.md` §B.1, §B.5, §H.2, §H.3, which the text now depends on.

### C3. §3 union rule should cite Q55
Add: "(GC-carrying types live only in collector-scanned storage, `spec/language.md` Q55)".

---

## Open decisions

| # | Question | Options |
|---|---|---|
| A3 | How are `dyn_own` payload lifetimes expressed? | `dyn_own(R + a)` bound (preferred) or `dyn_own(a, R)` |
| A5 | Are generic unions supported? | Remove (preferred) or define in §3 |
| A7 | Do `ptr(T)` and function pointers satisfy `PartialEq`? | No (preferred) or yes without `Eq` |
| A9 | Where is the authoritative error-code table? | New table in `errors.md` (preferred) or another file |
| A10 | Do `Dyn` and `dyn_*` coexist? | Document both and their roles, or replace one |
