# Proposal: Type System and Generics Extensions

Status: **Open (needs a decision)**
Affects: `spec/language.md` §4.3a, §4.3b, §9.8, Annex B; `spec/rules.md` §F.2 #7, §H.6; `spec/borrow-checker.md` §10.6.

## Problem

Five type-system features are currently **TBD**:
1. **Lifetime parameters on `struct`:** structs cannot currently store `ref(a, T)` or `mut(a, T)` fields (blocks iterators, parsers, and views).
2. **Generic structs & run-time generic functions:** §9.8 defines compile-time templates (`fn @`), but not `struct Vec(T: type) { ... }` or monomorphised `fn f[T: Ord](x: T)` syntax.
3. **Trait objects (`dyn R`):** `rules.md` §H.6 forbids runtime dispatch on requirements.
4. **Operator requirements:** `+`, `<`, `==` cannot yet be bound to requirements (`Ord`, `Add`, `Eq`, F.2 #7).
5. **Type aliases & C-style `union`:** needed for readability and C FFI layouts.

## Options

### A. Unified compile-time parameter syntax + explicit opt-ins
- **Generic structs & functions:** `struct Vec(T: type) { ... }` and `fn sort(T: type, xs: ^[]T) where Ord(T)` (reusing SafeC's existing `T: type` and `const n: u64` syntax, monomorphised at compile time).
- **Struct lifetimes:** `struct SliceIter(a: lifetime, T: type) { data: ref(a, []T), idx: u64 }`, checked by `borrow-checker.md` §10.6.
- **Type aliases & `union`:** `type Alias = T;` (transparent) and `union U { ... }` (field reads require `unsafe`).
- **Operator requirements:** map `<`/`<=`/`>`/`>=` to `Ord`, `+`/`-`/`*`/`/` to `Add`/`Sub`/`Mul`/`Div`, `==`/`!=` to `Eq` (same pattern as `Index*` in §7.1).
- **Trait objects:** `dyn_ref(a, R)` / `dyn_own(R)` as fat pointers `(data_ptr, vtable_ptr)` for object-safe requirements (those without `Self` in return position).
- Pros: stays 100% consistent with SafeC's existing `T: type` and `a: lifetime` syntax; no angle-bracket `<T>` parsing ambiguity.
- Cons: trait objects add vtable lowering to C99.

### B. Keep templates only; no struct lifetimes or trait objects
- Pros: smallest compiler.
- Cons: cannot write zero-copy iterators/parsers (need struct lifetimes) or plugin/callback tables (need trait objects or closures).

## Recommendation

**Option A**, staged in order: (1) type aliases + C `union`, (2) struct lifetimes, (3) generic structs/functions with `T: type`, (4) operator requirements, (5) fat-pointer trait objects.