# SafeC Type Inference

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/rules.md`, and `spec/borrow-checker.md`.

Related: `spec/language.md` (§2.2, §4.8, §6.1, §9.8), `spec/rules.md` (§D.1, §E.1, §G.5), `spec/borrow-checker.md` (§10.12).

---

## 1. Overview and pipeline placement

SafeC uses **constraint-based Hindley-Milner (HM) type inference** built on the compiler's obligation engine (`spec/rules.md` §E.1). The obligation engine runs in two distinct phases:

- **Step 4 (Type obligations):** generates and solves type-equality, requirement, field, and method obligations to produce a fully typed AST.
- **Steps 5–7 (Borrow and proof obligations):** runs borrow checking (`spec/borrow-checker.md` §10.12) and proof/contract checking (`spec/rules.md` §D.1) on the typed AST.

Type inference never runs after borrow checking, because borrow rules (`Copy` vs `own`, `ref`/`mut` exclusivity), method resolution (§6.7), and indexing (§7.1) all require concrete types.

---

## 2. Where types may be omitted

### Allowed
- **Local bindings (`§6.1`):** `var x = e;` and `const x = e;` infer `x`'s type bidirectionally from `e` and from subsequent uses in the enclosing function body.
- **Private functions:** a non-`pub`, non-`extern` `fn` may omit parameter types and/or its return type (`fn add(a, b) { return a + b; }`).
- **Closure parameters (`§7.6`):** `(x) => x + 1` infers parameter and return types from the expected function type or body usage.
- **Template `T: type` arguments (`§9.8`):** may be omitted at a call site when uniquely determined by the value arguments.

### Explicit signatures required (boundaries)
- **`pub fn` and `pub` methods:** explicit parameter and return types are required for separate compilation and C99 external linkage (`§6.6`).
- **`extern "C"` declarations:** explicit types are required for C ABI lowering (`§13.1`).
- **`law` and `fn @` proof defs:** explicit types are required for `rules.md` §B.2 and `judge` core files (§D.3).
- **`struct` and `enum` fields:** always explicit (`§4.3a`, §4.3b).
- **Top-level `var`/`const` globals:** explicit type or closed constant initializer (`§6.4`).

---

## 3. Obligation kinds (Step 4)

During Step 4, each omitted type creates a fresh unification variable `?T`. The type checker walks each function body and emits four kinds of obligations into the `Oblig` engine:

| Obligation | Meaning | Solved by |
|---|---|---|
| `Eq(T1, T2)` | `T1` and `T2` must be the same type (`§4.8`) | Robinson unification (union-find + occurs check) |
| `Req(R(T1, ...))` | types must satisfy requirement `R` (`rules.md` §B.3) | Satisfaction lookup (§H.4) once arguments are concrete |
| `HasField(T, f, F)` | `T` is a struct with visible field `f: F` | Struct lookup once `T` is concrete |
| `HasMethod(T, m, Sig)` | `T` declares visible method `m` with signature `Sig` | Method lookup (§6.7) once `T` is concrete |

Each obligation carries its source `span` and `origin`, reusing the structured diagnostic format of `spec/language.md` §15.1.

---

## 4. Unification, literals, and value-dependent types

- **Unification (`Eq`):**
  - Identical primitives and declared types unify trivially.
  - Compound types (`own(T)`, `ref(a, T)`, `mut(a, T)`, `gc(T)`, `ptr(T)`, `[N]T`, `[]T`, `(A) -> R`) unify structurally by unifying their component types.
  - **Occurs check:** unifying `?T` with a type containing `?T` is a compile-time error (infinite type).
  - **No implicit conversions (`§4.8`):** `i32` never unifies with `i64` or `f64`.
- **Untyped literals:**
  - An integer literal creates a constrained variable `?I` (`IntLit`). If unified with any concrete integer type (`i8`..`u64`), it takes that type (checked for range). If still unconstrained at the end of Step 4, it defaults to `i32` (`§4.1`).
  - A float literal creates `?F` (`FloatLit`), defaulting to `f64` (`§4.1`) if unconstrained.
- **Value-dependent types (`rules.md` §G.5):**
  - Unifying `[N]T1` with `[M]T2` unifies `T1 = T2` and checks `N == M` using §G.5.3 (normal-form syntactic equality). The inference engine does not solve arithmetic equations over value terms.

---

## 5. Private polymorphic functions and monomorphisation

When a private `fn` omits parameter or return types, HM generalizes its unconstrained type variables into an internal polymorphic scheme (for example `fn id(x) { return x; }` gets `forall ?A. (?A) -> ?A`).

- **Call-site monomorphisation:** each call to an inferred private `fn` instantiates fresh type variables, unifies them with the call's argument/result types, and generates a monomorphised copy (just as templates do in `§9.8`).
- **Deferred obligations:** `Req`, `HasField`, `HasMethod`, and operator checks (`+`, `<`, `x[k]`) on an unconstrained parameter `?T` are deferred on the scheme and discharged at each monomorphised call site once `?T` is concrete.
- **Recursive inferred functions:** a recursive private `fn` with an omitted return type must unify all recursive call sites to a single monomorphic signature (no polymorphic recursion); if ambiguous, the compiler asks for an explicit return type.
- **Unused private functions:** an inferred private `fn` that is never called in the translation unit and still has unconstrained type variables is checked for syntax/names only (or emits a warning); no C99 code is emitted for it.

---

## 6. Diagnostics and failure rules

Step 4 iterates unification and deferred-obligation resolution to a fixed point:

1. **Contradiction:** `Eq(T1, T2)` fails when `T1` and `T2` have different constructors; the diagnostic names both types and the spans that introduced them.
2. **Unsolved obligation:** if any `Req`, `HasField`, or `HasMethod` remains stuck after unification (for example, `x.len` where `x`'s type is never constrained), the compiler reports an ambiguity error asking for a type annotation on the binding or parameter.
3. **Unconstrained non-literal variable:** any remaining `?T` that is not an `IntLit` or `FloatLit` is an ambiguity error (no silent fallback to `void` or `Dyn`; `--dynamic` mode is a separate proposal).

---

## 7. Interaction with Steps 5–7

By the end of Step 4, every expression in every reachable function has a single concrete type and every private inferred function has been monomorphised. Step 5 (`spec/borrow-checker.md`) and Step 7 (`spec/rules.md` §D.1) see only concrete, monomorphic functions and require no changes.