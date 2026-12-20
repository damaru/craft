# Proposal: Proof Ergonomics, `calc` Blocks, and Linear-Arithmetic Normalization for Dependent Types

Status: **Adopted and implemented (M7, 2026-12-20)**
Target phase: **M7 (`proofs` & `judge` — Tier 4, order #16)** — add `cast_eq` and `std/proof.ring` / `calc` once M7's core proof checker is operational.
Amends: `spec/rules.md` §B.2, §C.3, §G.0, §G.5.3; `spec/grammar.md`.

---

## 1. Problem

SafeC's proof core (`spec/rules.md` §C.3) deliberately omits built-in arithmetic rules and external SMT solvers to keep `safec --judge` small (<2,000 LOC). While admirable for TCB minimalism, this creates two severe usability walls:

1. **Manual `rewrite` chains for trivial algebra:** Proving mundane integer identities (e.g., `(a + b) + c == a + (c + b)` or `n - 1 + 1 == n`) requires manually nesting `rewrite(lemma1(...), rewrite(lemma2(...), refl()))`, making proofs unreadable and brittle.
2. **Dependent-type usability cliff (`rules.md` §G.5.3):** Neutral dependent type arguments (such as `TensorView(a, T, R - 1)` vs. `TensorView(a, T, K)` when `K == R - 1` is in scope) only unify **syntactically**. Because runtime code cannot hold proof values (`rules.md` §G.0 #3) and C.3 does not normalize linear integer expressions, users cannot easily bridge `Array(T, N + 1)` and `Array(T, 1 + N)` or `Array(T, K)` without ugly `unsafe` casts.

---

## 2. Design Options

### Option A: Defer General Dependent Types to v2; Keep Const-Generics + `requires` in v1
Restrict type-level terms in v1 to constant literals, `const` parameters, and pure closed `comptime` expressions, deferring neutral dependent type indexing (`Array(T, n + 1)` with runtime/abstract `n`).
- **Pros:** Immediately eliminates the hardest usability cliff without bloating `judge`.
- **Cons:** Gives up statically-dimensioned `TensorView(a, T, R - 1)` abstractions in v1.

### Option B: Proof-Producing `std/algebra` Macro + Proof-Carrying Runtime Cast (`cast_type`) — **Recommended**
Keep `safec --judge` **100% unchanged in core logic** (zero built-in arithmetic solver in the TCB!) while solving both ergonomics problems cleanly *outside* the kernel:

1. **Standard-library proof-producing macro `std/proof.ring` / `calc` chains:**
   - Because SafeC already has `by check(name)` returning a checkable core proof term (`rules.md` §B.2) and hygienic macros, a `std/proof` comptime macro (`ring_eq(...)` / `linear_eq(...)`) can normalize polynomial/linear wrapping-integer expressions at compile time and **synthesize a core proof term** composed strictly of `rewrite` calls to `prelude/laws.sc`!
   - `safec --judge` only checks the synthesized `rewrite` tree—zero TCB growth.
   - Add lightweight equational-reasoning sugar (`calc` macro in `std/proof`, or `chain(step1, step2, ...)`) so human-written proofs read top-to-bottom instead of inside-out `rewrite` nests.
2. **Zero-cost, proof-checked runtime type cast (`proof_cast`) for dependent types:**
   - Runtime code still does not store `prop` values at runtime (`rules.md` §G.0 #3), *but* introduce a built-in zero-cost conversion form:
     ```safec
     cast_eq(expr, target_type, proof_expr)
     ```
   - `proof_expr` is an erased compile-time proof term of `eq(type, typeof(expr), target_type)` (or for a single type constructor `C(a1, ..., an)` -> `C(b1, ..., bn)`, proofs of `eq(Ti, ai, bi)` for each differing index argument).
   - At C99 lowering, `cast_eq` is completely erased (the two types have identical layout because their index arguments are provably equal).
   - `safec --judge` verifies `proof_expr` against the index equality, keeping runtime code completely proof-free while making dependent types genuinely usable!
3. **Bridge `requires` facts (`G |- e ==> true`) into `cast_eq` automatically:**
   - When `K == R - 1` is already known in the C.3a `requires` fact context `G`, `cast_eq(v, TensorView(a, T, K), by fact)` discharges the equality without writing a separate theorem.

---

## 3. Proposed Specification Changes

### 3.1 `spec/rules.md` §G.0 & §G.5.3
- Specify `cast_eq(val, TargetType, proof)` as an erased, zero-cost dependent-type transport expression:
  - Type-checks `val : C(a1, ..., ak)` and `TargetType = C(b1, ..., bk)` for the same type constructor `C` (or equal types).
  - For each differing term argument `ai != bi`, checks `proof` has type `eq(Ti, ai, bi)` (erased before C99 lowering).
  - Emits the proof term into the core file so `safec --judge` checks every `cast_eq`.
- Allow `by fact` as a shorthand proof argument to `cast_eq` when `G |- (ai == bi) ==> true` holds in the C.3a fact context.

### 3.2 `spec/stdlib.md` & `spec/lib/proof.md` (New Tier-1 Comptime Module)
- Add `std/proof` (Tier 1, comptime-only, zero runtime footprint) providing:
  - `proof.ring(lhs, rhs)`: proof-producing comptime checker/macro for wrapping integer ring identities (associativity, commutativity, distributivity, identity, negation) emitting core `rewrite` terms over `prelude/laws.sc`.
  - `proof.calc(...)`: readable step-by-step transitivity macro desugaring to nested `rewrite`.

---

## 4. Examples

```safec
use pf = include(std/proof.sc);

// Readable proof without touching judge TCB:
theorem add_rearrange(a: u64, b: u64, c: u64) -> eq(u64, (a + b) + c, a + (c + b))
    by check(pf.ring);

// Dependent-type index bridge in runtime code (erased at C99 lowering):
fn reshape(a: lifetime, T: type, const R: usize, const K: usize,
           v: TensorView(a, T, R - 1)) -> TensorView(a, T, K)
    requires(R > 0 && K == R - 1)
{
    return cast_eq(v, TensorView(a, T, K), by fact);
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Purely additive; existing `rewrite`/`refl` proofs and `safec --judge` core rules remain intact.
- **Open Question:** Should `std/proof.ring` be shipped in v1, or should general neutral dependent types (`TensorView(a, T, R - 1)`) be gated behind an experimental pragma until `std/proof` matures? Recommendation: implement `cast_eq` in the spec now so dependent types have a complete story, and keep `std/proof` as a standard Tier-1 comptime library.
