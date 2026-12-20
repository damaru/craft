# Proposal: Widen Implied Bounds on Constrained Types and Allow Lifetime Subsumption in `satisfy`

Status: **Adopted and implemented (ISS-683, Q156, 2026-12-20)** — implemented in `sema/check_body.c` and `check/regions.c`.
Target phase: **M4 (`generics-requirements` — Tier 1, pick up now, order #3; lifetime subsumption enforced in M5)** — widen Q156 implied bounds in M4's bound collector and allow Q154 lifetime subsumption in `satisfy` matching.
Amends: `spec/generics.md` §1 (Q156), §4; `spec/rules.md` §B.3 (Q154).

---

## 1. Problem

Two overly restrictive rules in `spec/generics.md` cause significant boilerplate in generic SafeC code:

### 1.1 Viral `where` Bound Repetition (Narrow Implied Bounds, Q156)
Under `spec/generics.md` §1 (Q156), a constrained type like `struct Map(K: type, V: type) where Hash(K), Eq(K)` or `struct Cell(T: type) where Copy(T)` implies its `where` bounds **only** inside `Map`'s own methods and `satisfy` blocks whose 1st argument is `Map(K, V)`.

Every other generic function that merely accepts a `Map(K, V)` or `Cell(T)` must repeat the bounds manually—even if it only calls `m.get(k)` or passes `m` along:
```safec
// Today: must repeat `where Hash(K), Eq(K)` on EVERY generic function touching Map!
fn lookup_or_zero(K: type, m: &Map(K, i32), k: &K) -> i32
    where Hash(K), Eq(K)   // Redundant: `Map(K, i32)` CANNOT even exist without Hash(K), Eq(K)!
{
    return m.get(k) or 0;
}
```

### 1.2 Exact Lifetime Matching in `satisfy` (No Lifetime Subsumption, Q154)
Under `spec/generics.md` §4 and `spec/rules.md` §B.3 (Q154), a function bound to a requirement operation in `satisfy` must match the requirement signature **literally** after lifetime elision—no lifetime subsumption is allowed.

If a requirement expects `fn get(a: lifetime, self: ref(a, T)) -> ref(a, i32)` and a concrete type has a more general method `fn MyType.get(self: &MyType) -> ref(static, i32)` (which is *strictly more general*, since `static` outlives every `a`), the user is forced to write a trivial forwarding wrapper function just to satisfy the requirement.

---

## 2. Design

### 2.1 Well-Formedness Implied Bounds in Function Signatures (Widening Q156)
Because `spec/generics.md` §1 already guarantees that every type expression `S(args...)` is checked against `S`'s `where` bounds at every construction and instantiation site, **any function whose parameter or return type contains `S(args...)` can never be called unless `S`'s `where` bounds hold**.

Therefore, widen implied bounds cleanly:
- Inside any function `fn f(...) -> R`, method, or `satisfy` block, every requirement-only `where` constraint of every type constructor `S(args...)` appearing in the function's **parameter types or return type** is automatically in scope as an **implied bound** (recursively through type arguments, e.g., `Option(Map(K, V))` implies `Hash(K)` and `Eq(K)`).
- Keep the existing restriction that `struct`/`enum`/`union` `where` clauses are **requirement-only** (no propositions/contracts) so implied bounds never introduce hidden proof obligations or cycles.
- **No semver surprise:** Implied bounds only expose requirements that are *already* part of the public `struct`/`enum` declaration's `where` clause.

### 2.2 Lifetime Subsumption (Contravariant/Covariant Subtyping) in `satisfy` (Amending Q154)
SafeC already has a single, well-defined subtyping relation: **region subsumption via variance** (`spec/borrow-checker.md` §10.6).

Instead of requiring literal syntactic equality of lifetime signatures in `satisfy`:
- When binding a concrete function `f` to a requirement operation `op`, check that `f`'s instantiated signature is a **subtype** of `op`'s required signature under SafeC's existing lifetime variance rules (i.e., `f` may accept shorter/independent input lifetimes and return longer lifetimes such as `static`, or require fewer outlives bounds than `op`).
- Concrete types (ignoring lifetimes) must still match **exactly** (no implicit value coercions).
- At C99 lowering, lifetimes are erased anyway, so a lifetime-more-general function has the **exact same C99 ABI** as the requirement operation (even in `dyn_*` vtables—zero wrapper thunks needed!).

---

## 3. Proposed Specification Changes

1. **`spec/generics.md` §1 (Amends Q156):**
   - Extend implied bounds from "`S`'s own methods and satisfactions" to "any function, method, or satisfaction whose parameter or return types contain `S(args...)` (transitively through type arguments)."
2. **`spec/generics.md` §4 & `spec/rules.md` §B.3 (Amends Q154):**
   - Replace exact lifetime signature equality for `satisfy` operation bindings with **lifetime-subsumption compatibility**: `f` satisfies `op` if, after instantiating `op`'s type/const parameters, `f`'s non-lifetime types match `op` exactly and `f`'s function type is a lifetime subtype of `op`'s function type (existing variance rules of `borrow-checker.md` §10.6).

---

## 4. Examples

```safec
// 1. Implied bounds — no redundant `where Hash(K), Eq(K)` needed:
fn lookup_or_zero(K: type, m: &Map(K, i32), k: &K) -> i32 {
    return m.get(k) or 0; // Hash(K) and Eq(K) are implied by `Map(K, i32)`!
}

// 2. Lifetime subsumption in satisfy — no boilerplate wrapper needed:
requirement Label(T: type) {
    fn label(a: lifetime, self: ref(a, T)) -> str(a);
}

struct Tag {}
fn Tag.label(self: &Tag) -> str(static) { return "tag"; }

satisfy Label(Tag) {
    const label = Tag.label; // OK: str(static) <: str(a) for all `a`!
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Strictly backward-compatible relaxation of two overly strict rules. Existing explicit `where` bounds and wrapper functions continue to compile without error.
- **Open Question:** Should `safec` emit a lint for redundant `where` bounds that are already implied? Recommendation: no (keep `allow` / omit) so users who prefer explicit documentation on `pub fn` signatures are never nagged.
