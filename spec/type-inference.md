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
- **Private functions:** a non-`pub`, non-`extern` `fn` may omit parameter types and/or its return type (`fn add(a, b) { return a + b; }`), within the mode rule below.
- **Type holes:** in any type written in a private `fn` signature, a local binding or a closure parameter, `_` in type position is a hole that Step 4 infers like an omitted type: `x: ref(_)`, `y: ^[]_`, `z: own(_)`, `v: [3]_`. A hole stands for a type, never for a lifetime (lifetimes are elided or named, `spec/borrow-checker.md` §10.6); `ref(_, T)` keeps its existing meaning of an elided lifetime. Holes are not allowed in `pub` signatures, `extern` declarations, struct or enum fields, laws, or top-level globals, for the reasons below.

- **`typeof(e)` (Q199):** in any type position, `typeof(e)` is replaced in Step 4 by the inferred type of `e`, which is type-checked and never run (`spec/language.md` §4.2). Lifetimes in the result are fresh elided regions, so a lifetime-bearing `typeof` is allowed only where elided types are (E324 in a `pub` signature or a field). It names a type the operand already states, so it does not infer an ownership or access mode.

### Ownership and access modes are never inferred (Q100)
Design rule 2 (`spec/requirements.md` §0) requires the source to say where a choice changes ownership or access. An omitted parameter type, an omitted return type, and a hole `_` that stands alone as a whole parameter or return type are therefore inferred only to a **plain value type**: a type whose outermost constructor is none of `own`, `ref`, `mut`, `slice`, `slice_mut`, `str`, `ptr`, `gc`, `dyn_ref`, `dyn_mut`, `dyn_own`, and that is not a function or closure type. Inside a plain value type, components are inferred freely (an inferred `[3]?T` or `Pair(?A, ?B)` is a plain value type even if `?A` is later a borrow, which is then subject to the struct-lifetime rules of `spec/generics.md` §2).
- If Step 4 would have to solve an omitted parameter type (or a standalone hole) to a type whose outermost constructor is one of the pointer, borrow, slice, string, trait-object or function constructors above, the result is an error at the parameter, asking for the mode to be written. The fix the diagnostic suggests is the written constructor with a hole inside it, for example `x: ref(_)`, `x: ^_`, `x: own(_)`, `x: []_` or `x: str`. The error is E305 (`spec/language.md` §15.2).
- The same rule applies to an omitted return type. An inferred private function cannot return a borrow, slice or `str` unless its signature writes the constructor; the result's lifetime then follows the elision rules of `spec/borrow-checker.md` §10.6, and E010 applies when elision does not decide it.
- Local bindings (`var x = e;`, `const x = e;`) and closure parameters are exempt: their type, including its mode, is that of the initializer or of the expected function type, which the source already states at the expression (`&a`, `^a`, `box(...)`), so nothing is inferred that the source does not show.
- A parameter whose type is a plain value type is passed by value: it is copied when the type is `Copy` and moved otherwise (`spec/borrow-checker.md` §10.2). Whether an inferred plain value type is `Copy` is a property of the type, not of the inference, so a move is never introduced by inference that the type itself would not make.
- **Closure parameters (`§7.6`):** `(x) => x + 1` infers parameter and return types from the expected function type or body usage.
- **Generic `T: type` arguments (`§9.8`, `spec/generics.md` §1):** may be omitted at a call site when uniquely determined by the value arguments.

### Explicit signatures required (boundaries)
- **`pub fn` and `pub` methods:** explicit parameter and return types are required for separate compilation and C99 external linkage (`§6.6`).
- **`extern "C"` declarations:** explicit types are required for C ABI lowering (`§13.1`).
- **`law` and `comptime fn` proof defs:** explicit types are required for `rules.md` §B.2 and `judge` core files (§D.3).
- **`struct` and `enum` fields:** always explicit (`§4.3a`, §4.3b).
- **Top-level `var`/`const` globals:** explicit type or closed constant initializer (`§6.4`).

---

## 3. Obligation kinds (Step 4)

During Step 4, each omitted type creates a fresh unification variable `?T`. The type checker walks each function body and emits four kinds of obligations into the `Oblig` engine:

| Obligation | Meaning | Solved by |
|---|---|---|
| `TyEq(T1, T2)` | `T1` and `T2` must be the same type (`§4.8`) | Robinson unification (union-find + occurs check) |
| `Req(R(T1, ...))` | types must satisfy requirement `R` (`rules.md` §B.3) | Satisfaction lookup (§H.4) once arguments are concrete; with `out` parameters, improvement first derives the `out` arguments from the concrete input tuple (`rules.md` §H.2) |
| `HasField(T, f, F)` | `T` is a struct with visible field `f: F` | Struct lookup once `T` is concrete |
| `HasMethod(T, m, Sig)` | `T` declares visible method `m` with signature `Sig` | Method lookup (§6.7) once `T` is concrete |

Each obligation carries its source `span` and `origin`, reusing the structured diagnostic format of `spec/language.md` §15.1.

- **`out` parameters (`rules.md` §H.2, ISS-681).** A requirement may declare trailing output type parameters with `out`, `R(In_1, ..., In_m, out Out_1, ..., out Out_k)`. When solving `Req(R(In_1, ..., In_m, ?Out_1, ..., ?Out_k))` in Step 4, as soon as all input parameters are known (ground, or matched against an in-scope `where` bound or the unique satisfaction) and an `out` position is still a variable, the solver looks up the unique satisfaction whose input tuple matches the inputs and `TyEq`-unifies each `?Out_j` with that satisfaction's determined output type, before the obligation is dispatched. So a call of `fn first_edge(G: type, N: type, E: type, g: &G, n: N) -> Option(E) where Graph(G, N, E)` with `(g, n)` infers `N` and `E` from `g`'s type without explicit type arguments. With no unique satisfaction for the concrete input tuple nothing is improved: the obligation is unresolved while an `out` position is a variable (ambiguity, `§6`) and, once every argument is known, it fails as an unsatisfied constraint (E505, `rules.md` §H.4). The same rule covers the prelude's `Iterator`, `IntoIter`, `Deref`, `DerefMut`, `AsSlice` and `AsSliceMut` and every user requirement alike.

---

## 4. Unification, literals, and value-dependent types

- **Unification (`TyEq`; not the `Eq(T)` requirement):**
  - Identical primitives and declared types unify trivially.
  - Compound types (`own(T)`, `ref(a, T)`, `mut(a, T)`, `gc(T)`, `ptr(T)`, `[N]T`, `[]T`, `(A) -> R`) unify structurally by unifying their component types. Lifetime arguments are not unified in Step 4: Step 4 treats every lifetime position as a region variable, and Step 5 solves regions with outlives constraints and variance (`spec/borrow-checker.md` §10.6), so region subsumption never causes a Step-4 mismatch.
  - **Occurs check:** unifying `?T` with a type containing `?T` is error E312 (infinite type).
  - **No implicit conversions (`§4.8`):** `i32` never unifies with `i64` or `f64`.
  - **Diverging calls (Q149):** a call of `trap`, `unreachable`, `longjmp` or a function declared `diverges` (`spec/language.md` §8.2) creates no `TyEq` obligation against its context: it is accepted where any type is expected, and its own type is `void`. There is no bottom type. A `diverges` function has result type `void` and the function type `fn(A...) -> void` when named as a value; the marker is not part of the type, so inference never sees it.
- **Untyped literals:**
  - An integer literal creates a constrained variable `?I` (`IntLit`). If unified with any concrete integer type (`i8`..`u64`, `usize`, `isize`, or a C-ABI integer type `c_*` of `spec/language.md` §13.2), it takes that type (checked for range; for `usize`, `isize` and the `c_*` types, against the target's range for that C type, at least the C99 minimum range). If still unconstrained at the end of Step 4, it defaults to `i32` (`§4.1`). The range check applies after defaulting too: a literal that does not fit its final type, including the default `i32`, is an error (`spec/language.md` §5, Q83).
  - A float literal creates `?F` (`FloatLit`), defaulting to `f64` (`§4.1`) if unconstrained.
- **Value-dependent types (`rules.md` §G.5):**
  - Unifying `[N]T1` with `[M]T2` unifies `T1 = T2` and checks `N == M` using §G.5.3 (normal-form syntactic equality). The inference engine does not solve arithmetic equations over value terms.

---

## 5. Private polymorphic functions and monomorphisation

When a private `fn` omits parameter or return types (or writes holes `_`), HM generalizes its unconstrained type variables into an internal polymorphic scheme (for example `fn id(x) { return x; }` gets `forall ?A. (?A) -> ?A`). A scheme variable that stands for a whole parameter or return type is restricted to plain value types (§2, Q100): instantiating it with a pointer, borrow, slice, string, trait-object or function type at a call is an error at the call that asks for the mode to be written in the callee's signature, and a variable inside a written constructor (`x: ref(_)`) is unrestricted.

- **Call-site monomorphisation:** each call to an inferred private `fn` instantiates fresh type variables, unifies them with the call's argument/result types, and generates a monomorphised copy (as generic functions are instantiated, `§9.8`). Each copy is emitted as a `static` C function under its mangled name (`spec/language.md` §6.8, Q71); one copy is shared by all calls with the same concrete types in the translation unit.
- **Inferred constraints, checked at definition (Q99):** `Req` obligations and operator checks (`+`, `<`, `x[k]`, through the requirements of `spec/generics.md` §4 and `spec/language.md` §7.1) on an unconstrained parameter `?T` become inferred `where` constraints of the scheme, as if the programmer had written them. The body is then checked once at its definition, like a generic function (`spec/language.md` §9.8), and a call checks only those constraints with the concrete types (E505). `HasField` and `HasMethod` obligations on an unconstrained `?T` cannot be expressed as constraints: they are an ambiguity error at the definition (§6), asking for a parameter type. An instantiation therefore never reports a type or borrow error inside the inferred function's body.
- **Recursive inferred functions:** a recursive private `fn` with an omitted return type must unify all recursive call sites to a single monomorphic signature (no polymorphic recursion); if ambiguous, the compiler asks for an explicit return type.
- **Unused private functions:** every private inferred `fn` undergoes full Step 4 (HM inference + generalisation) and Step 5 (borrow checking) at its definition site regardless of its call-site count; Step 6 (monomorphisation) emits C99 code only for reachable instantiations. An inferred private `fn` that is never called and still has unconstrained type variables is generalised into a polymorphic scheme (reporting E311, E305 and E505 as for a called one) but produces no C99 code.

---

## 6. Diagnostics and failure rules

Step 4 iterates unification and deferred-obligation resolution to a fixed point:

1. **Contradiction:** `TyEq(T1, T2)` fails when `T1` and `T2` have different constructors; the diagnostic names both types and the spans that introduced them.
2. **Unsolved obligation:** if any `Req`, `HasField`, or `HasMethod` remains stuck after unification (for example, `x.len` where `x`'s type is never constrained), the compiler reports an ambiguity error asking for a type annotation on the binding or parameter.
3. **Unconstrained non-literal variable:** any remaining `?T` that is not an `IntLit` or `FloatLit` is ambiguity error E311 (no silent fallback to `void` or `Dyn`; defaulting to `Dyn` happens only in a dynamic file, `spec/dyn.md` §3, before Step 4).

---

## 7. Interaction with Steps 5–7

By the end of Step 4, every expression in every reachable function has a single concrete type and every private inferred function has been monomorphised. Step 5 (`spec/borrow-checker.md`) and Step 7 (`spec/rules.md` §D.1) see only concrete, monomorphic functions and require no changes.