# Proposal: User-Defined Determining Requirements (Associated-Type Functional Dependencies)

Status: **Adopted and implemented (ISS-681, M4, 2026-12-20)** — general `out` parameters implemented in `sema/coherence.c` and `sema/solve_req.c`.
Target phase: **M4 (`generics-requirements` — Tier 1, pick up now, order #1)** — implement general `out` parameters directly in M4's requirement solver and `.sci` schema instead of hardcoding 6 prelude names.
Amends: `spec/rules.md` §H.2; `spec/generics.md` §1, §4; `spec/grammar.md`; `spec/type-inference.md` §3.

---

## 1. Problem

`spec/rules.md` §H.2 defines **determining requirements**—multi-parameter requirements where the 1st argument uniquely determines the remaining type arguments (functioning like Rust's associated types or Haskell's functional dependencies). Today, this mechanism is **hardcoded to 6 prelude requirements only**:
- `Iterator(T, Item)`
- `IntoIter(T, Iter, Item)`
- `Deref(T, Target)`
- `DerefMut(T, Target)`
- `AsSlice(T, Elem)`
- `AsSliceMut(T, Elem)`

User-defined libraries cannot declare determining requirements. This creates a major expressiveness and type-inference ceiling for real generic libraries:
- A graph library cannot write `requirement Graph(G: type, out Node: type, out Edge: type)` so that `G` determines `Node` and `Edge`.
- A codec/serialization library cannot write `requirement Decoder(D: type, out Err: type)` without forcing every caller to manually annotate `Err` on every generic function call.
- A collections library cannot define `requirement MapLike(M: type, K: type, out V: type)` where `(M, K)` uniquely determines `V`.

---

## 2. Design

Generalize §H.2's already-implemented functional-dependency machinery to **any user-defined `requirement`** using a minimal, self-documenting `out` modifier on output type parameters:

### 2.1 Syntax
Mark determined (output) type parameters in a `requirement` declaration with `out`:
```safec
pub requirement Iterator(T: type, out Item: type) {
    fn next(self: ^T) -> Option(Item);
}

pub requirement Index(T: type, K: type, out V: type) {
    fn get(a: lifetime, self: ref(a, T), key: K) -> ref(a, V);
}

pub requirement Graph(G: type, out Node: type, out Edge: type) {
    fn neighbors(a: lifetime, self: ref(a, G), n: Node) -> []Edge;
}
```
- **Input parameters:** all parameters *without* `out` (at least one, starting with the 1st parameter `T` so the two-place orphan rule §H.3 applies unchanged).
- **Output parameters:** parameters marked `out` (must be `type` parameters, not `lifetime` or `const` parameters in v1).

### 2.2 Coherence Rule (Generalizing §H.2)
For any requirement `R(In_1, ..., In_m, out Out_1, ..., out Out_k)`:
- **Uniqueness (C2, generalized):** Two satisfactions `satisfy R(A_1, ..., A_m, B_1, ...)` and `satisfy R(A'_1, ..., A'_m, B'_1, ...)` whose **input** argument tuples `(A_1..A_m)` and `(A'_1..A'_m)` unify (ignoring `where` clauses and lifetimes) are **overlap error E506**, even if their `out` arguments differ!
- **Orphan rule (§H.3):** Unchanged—checked on the requirement `R` and the head type of the 1st input argument `In_1`.
- **Modular & link-time checking:** Identical to the existing check for `Iterator`/`IntoIter` in `spec/modules-and-tooling.md` §5; `.sci` records the `out` parameter bitmask of each `requirement`.

### 2.3 Type Inference Integration (`spec/type-inference.md` §3)
When solving `Req(R(In_1, ..., In_m, ?Out_1, ..., ?Out_k))` in Step 4:
- Once all input parameters `In_1..In_m` are known (ground or matched against an in-scope `where` bound or unique `satisfy`), the solver immediately unifies `?Out_j` with the determined output types via `TyEq`.
- Call sites of `fn first_edge(G: type, N: type, E: type, g: &G, n: N) -> Option(E) where Graph(G, N, E)` infer `N` and `E` automatically from `g: &MyGraph` without needing explicit type arguments!

### 2.4 Optional Elision Sugar in `where` Bounds (Future-Compatible)
Even without special projection syntax (`G::Node`), `out` parameters already make `where Graph(G, N, E)` infer `N` and `E` at every call site. The 6 prelude requirements (`Iterator`, `IntoIter`, `Deref`, `DerefMut`, `AsSlice`, `AsSliceMut`) simply become ordinary `requirement` declarations using `out`—removing hardcoded compiler special cases!

---

## 3. Proposed Specification Changes

1. **`spec/grammar.md` (`generic_param` in `requirement_decl`):** Allow optional `out` prefix before `ident ":" "type"` in `requirement` parameter lists (`out` is a contextual keyword only in `requirement` param position).
2. **`spec/rules.md` §H.2:** Replace the hardcoded 6-requirement list with the general `out`-parameter functional-dependency rule; update the 6 prelude requirements to use `out`.
3. **`spec/type-inference.md` §3:** Generalize the `Req` constraint solver to fire `TyEq` unification on `out` parameters whenever input parameters match a unique `satisfy` or in-scope `where` bound.
4. **`spec/modules-and-tooling.md` §2.1 & §5:** Record the `out` parameter mask in `.sci` and enforce generalized C2 overlap at both unit-check and whole-program link time.

---

## 4. Examples

```safec
pub requirement Codec(C: type, out Err: type) {
    fn decode(self: ^C, bytes: []u8) -> i32 or Err;
}

pub fn decode_twice(C: type, E: type, c: ^C, a: []u8, b: []u8) -> (i32, i32) or E
    where Codec(C, E)
{
    const x = c.decode(a)?;
    const y = c.decode(b)?;
    return Ok((x, y));
}

// Caller passes only `&mut my_codec, buf1, buf2` — `C` and `E` are both inferred!
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Strictly additive and *simplifies* the compiler by replacing 6 hardcoded prelude special cases with one clean general rule.
- **Open Question:** Should `out` parameters be allowed on `const` parameters too (e.g., `requirement FixedSize(T: type, out const N: usize)`)? Recommendation: yes, it follows the exact same input-tuple unification rule with negligible extra complexity.
