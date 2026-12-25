# Proposal: Optional Refinement Types and `ghost` Dependent Indices

Status: **Stages 1–3 implemented** (refinement types `{ x: T | P(x) }`, value-parameterized refinement aliases, struct invariants `where I(self);`, `ghost` parameters/fields/generics/locals & `prop(P)` witnesses with non-interference checks and complete erasure before SIR/C lowering; Stage 4 external SMT prover bridge remains future work).
Amends/relates: `spec/language.md` §4 (types), §5.2–§5.4 (generics, const parameters), §13 (contracts, laws, proofs), `spec/grammar.md`, `spec/borrow-checker.md`, `compiler/src/proof/`, `compiler/src/sir/bounds.c`.
Motivation: Close the ergonomic and verification gap between Craft's contract/proof system and dependently typed systems languages (such as Lean, Liquid Haskell, and Rattle/AnTT) while preserving Craft's C99/LLVM/Wasm ABI, statically known layouts, fast compilation, and gradual verification model.

---

## 1. Problem

Craft already supports:
- `const N: T` generic parameters (`[N]T`, `ConstTerm` arithmetic),
- function contracts (`requires`, `ensures`, `decreases`, `old(...)`), `law`, and `theorem` with gradual discharge (`proof`, `test`, `check`, `assume`, `--require=proved`),
- static bounds-check elision in SIR (`bounds.c` -> `PJF_UNCHECKED`), and
- compile-time-only erased types (`prop`, `token`, `type`).

However, expressing value-dependent invariants today has three ergonomic and compositional limits:

1. **Invariants cannot travel with types.**  
   A precondition like `requires(b != 0)` or `requires(i < xs.len)` must be repeated on every function signature, struct consumer, and helper call. There is no way to name `NonZero` or `Index(xs.len)` once and let the type system carry the guarantee.
2. **No erased runtime-value indices or proof witnesses.**  
   `const N: usize` requires a compile-time constant. Functions operating on runtime-sized buffers (e.g., `Vec(T, n)` with `append(a: Vec(T, n), b: Vec(T, m)) -> Vec(T, n + m)` or `binary_search` requiring a sorted slice) cannot index types by runtime values or pass erased proof witnesses without either runtime overhead or manual `requires` repetition.
3. **Proof facts are under-utilized by lowering.**  
   Even when a caller proves `b != 0` or `i < xs.len`, lowering only elides checks for patterns directly recognized in `bounds.c`, rather than systematically consuming type-level refinement facts.

At the same time, **full unified dependent type theory** (where types depend on arbitrary runtime functions, e.g., `fn f(b: bool) -> if b { i32 } else { str }`) would break statically known `sizeof`/`alignof`, monomorphisation, C ABI compatibility, and fast compilation.

---

## 2. Design Goals & Non-Goals

### Goals
1. **100% opt-in.** Code that does not use refinement types or `ghost` parameters compiles identically with zero extra compile-time cost.
2. **Zero runtime & ABI overhead (complete erasure).** Every refinement type `{ x: T | P(x) }` has the exact same representation, size, alignment, and C ABI as `T`. Every `ghost` parameter, field, local, and proof witness is completely erased before SIR/C/LLVM/Wasm emission.
3. **Gradual verification preserved.** Refinement obligations integrate directly with Craft's existing discharge system (`proof`, `test`, `check`, `assume`, `--require=proved|tested|assumed`).
4. **Proof-driven check elision.** Verified refinements feed directly into SIR lowering to elide bounds checks, division-by-zero checks, and shift/cast traps.
5. **External prover extensibility.** Keep Craft's zero-dependency built-in judge as the default while allowing `--emit-core` obligations to be discharged by optional external provers (SMT/dependent checkers) for deep mathematical invariants.

### Non-Goals
- **No runtime-varying layouts.** `sizeof(T)` and `alignof(T)` remain compile-time constants determined solely by `LayoutModel` and `TargetCfg`.
- **No `Type : Type` universe hierarchy or tactic language in core Craft.** Type-level branching at compile time continues to use `comptime fn` + `when`; runtime-tagged choice continues to use `enum`.
- **No mandatory proofs.** Unrefined Craft remains the default; adopting refinements is incremental per module or per function.

---

## 3. Tier 1 — Refinement Types and Struct Invariants

### 3.1 Syntax (`spec/grammar.md`)

A **refinement type** attaches a pure boolean predicate to a base type:

```ebnf
refinement_type = "{" ident ":" type "|" expr "}" ;
```

Parameterized type aliases may accept value parameters when their body is a refinement type (or uses those parameters only in refinement predicates / `ghost` positions):

```craft
pub type NonZero = { x: i32 | x != 0 };
pub type Positive = { x: i32 | x > 0 };
pub type Index(n: usize) = { i: usize | i < n };
pub type Bounded(lo: i32, hi: i32) = { x: i32 | lo <= x && x <= hi };
```

Usage in signatures and locals:

```craft
pub fn div(a: i32, b: NonZero) -> i32 {
    return a / b; // b != 0 known from type; division-by-zero check elided
}

pub fn get(T: type, xs: []T, i: Index(xs.len)) -> &T {
    return &xs[i]; // i < xs.len known from type; bounds check elided
}
```

**Struct invariants** attach a predicate to a `struct` declaration:

```craft
pub struct Range {
    pub lo: i32,
    pub hi: i32,
} where self.lo <= self.hi;
```

### 3.2 Predicate Well-Formedness
A refinement predicate `P(x)` must implement the exact same purity/specification rules as `requires`/`ensures` (`spec/language.md` §13):
- No side effects, no `unsafe`, no mutation, no non-terminating calls.
- May reference the bound variable `x`, enclosing immutable (`const`) parameters/locals in scope (e.g., `xs.len` in `Index(xs.len)`), `comptime` constants, pure functions, and `forall`/`exists` quantifiers.
- Must have type `bool`.

### 3.3 Subtyping, Coercion, and Proof Obligations

Let `base(T)` denote the underlying unrefined type of `T`.

1. **Weakening (erasure / upcast): `{ x: T | P(x) } <: T`**  
   Always valid implicitly with zero cost. A `NonZero` can be passed anywhere an `i32` is expected.
2. **Strengthening (refinement introduction): `v: T` as `{ x: T | P(x) }`**  
   Generates proof obligation `P(v)` in the current path-sensitive context (including dominating `if` conditions, `match` arms, `requires` clauses, and other refined bindings in scope):
   ```craft
   fn safe_div(a: i32, b: i32) -> Option(i32) {
       if b == 0 { return None; }
       // Path condition `b != 0` discharges `NonZero` automatically:
       return Some(div(a, b));
   }
   ```
   When the built-in judge cannot discharge `P(v)` automatically, the caller may:
   - supply an explicit runtime check (`if !(b != 0) { ... }`), or
   - discharge explicitly with `by check` (runtime trap on failure) or `by assume("reason")` (subject to `--require=proved` policy).
3. **Refinement subsumption: `{ x: T | P(x) } <: { x: T | Q(x) }`**  
   Valid iff `forall x: T => P(x) ==> Q(x)` is discharged (e.g., `Positive <: NonZero`).
4. **Function parameter & return desugaring:**
   - A parameter `p: { x: T | P(x) }` is semantically equivalent to `p: T` plus `requires(P(p))`.
   - A return type `{ r: T | Q(r) }` is semantically equivalent to return type `T` plus `ensures(Q(result))`.
   - A `struct S { ... } where I(self)` requires `I(v)` at every `S { ... }` construction and after any mutation through `^S`, and makes `I(s)` available as an assumption whenever a valid `s: S` or `&S` is in scope.

### 3.4 Mutability and Borrowing (`^T`)
Refinements interact with Craft's borrow checker (`spec/borrow-checker.md`) via three clean rules:
1. **Shared borrow `&{ x: T | P(x) }`** is covariant in the predicate: `&Positive <: &NonZero <: &i32`.
2. **Exclusive borrow `^{ x: T | P(x) }`** is **invariant** in the predicate (you cannot pass `^Positive` where `^i32` is expected, because the callee could write `-1` and break the invariant).
3. **Field mutation on a struct with an invariant (`where I(self)`)**: inside the defining module, mutating fields of `self: ^S` may temporarily break `I(self)` within a function body, provided `I(self)` is re-established at every return/exit point and before passing `self` to external code (matching Craft's `mut` contract / `old(...)` semantics). Outside the defining module, public fields participating in `I(self)` are read-only unless updated through methods of `S`.

### 3.5 Erasure & SIR Lowering
- Before SIR construction (or during HIR -> SIR lowering), every refinement type `{ x: T | P(x) }` erases to `base(T)` while attaching proven facts to `SirBody` / `BodyFacts`.
- `src/sir/bounds.c` and arithmetic lowering consume proven facts from refined locals and parameters to set `PJF_UNCHECKED` on `PJ_INDEX` and elide division-by-zero / shift-range traps where statically guaranteed.

---

## 4. Tier 2 — `ghost` Indices and Proof Witnesses

Tier 2 adds a contextual keyword `ghost` for **erased runtime-value indices and proof terms**.

### 4.1 `ghost` Parameters, Fields, and Locals

```craft
// Value-indexed vector: `n` is tracked statically, erased at runtime.
pub struct Vec(T: type, ghost n: usize) {
    ptr: ptr T,
    len: usize,
    cap: usize,
} where self.len == n && self.len <= self.cap;

pub fn Vec.append(T: type, ghost n: usize, ghost m: usize,
                  a: Vec(T, n), b: Vec(T, m)) -> Vec(T, n + m) {
    ...
}
```

### 4.2 Erased Proof Witnesses (`prop(P)`)

Functions can require or return explicit proof witnesses for properties that are expensive or impossible to check at runtime:

```craft
pub fn binary_search(
    xs: []i32,
    target: i32,
    ghost sorted: prop(is_sorted(xs)),
) -> Option(Index(xs.len)) {
    ...
}
```

- `prop(P)` is a compile-time/erased witness type (zero size, `DF_COMPTIME_ONLY`-style erasure; cannot be inspected at runtime or stored in non-`ghost` fields).
- A witness of `prop(P)` is constructed by a `theorem` or `proof(...)` block, or automatically synthesized by the judge when `P` is already provable in context.

### 4.3 Non-Interference & Erasure Rules (Soundness Invariant)

To guarantee that erasing `ghost` code never changes observable runtime behavior:

1. **No ghost-to-runtime flow:** A `ghost` value may never be assigned to a runtime variable, returned in a non-`ghost` return slot, passed to a non-`ghost` parameter, or branched on in a runtime `if`/`match`/`while` condition.
2. **Runtime-to-ghost flow is allowed:** Immutable runtime values (`const` bindings, `xs.len`, pure field reads) may be read inside `ghost` expressions and type indices.
3. **Ghost purity & termination:** `ghost` blocks/functions must be pure and terminating (no I/O, no `unsafe`, no mutation of runtime state, no traps).
4. **Complete erasure:** Before SIR -> C/LLVM/Wasm codegen:
   - `ghost` parameters are dropped from the lowered function signature (so `extern "C"` and `LayoutModel` never see them).
   - `ghost` struct fields have size 0 and contribute nothing to struct layout.
   - `ghost` statements and `prop(P)` values produce zero instructions.

---

## 5. Symbolic Normalization & External Prover Bridge

### 5.1 Built-in Symbolic Normalization (`ConstTerm` / `src/proof/`)
To make indexed types ergonomic (e.g., matching `Vec(T, a + b)` with `Vec(T, b + a)` or `Vec(T, n + 0)` with `Vec(T, n)`):
- Normalize linear integer expressions over `ConstTerm` + `ghost` variables into canonical sorted sum-of-products form (`c0 + c1*v1 + c2*v2 + ...`), handling commutativity, associativity, and identity automatically.
- Propagate equality/inequality facts from dominating `if`/`match` branches and `requires` clauses into the local proof context.

### 5.2 Optional External Prover via `--emit-core`
- Craft's built-in judge remains the default (fast, deterministic, zero external dependencies).
- Add an optional `--prover=builtin|z3|cvc5|external:<cmd>` flag that translates Core proof obligations (`--emit-core`) to SMT-LIB2 (or a proof-assistant backend) and caches results in `--proof-cache=DIR` (keyed by obligation hash).
- Any obligation unprovable by the built-in judge can either be discharged by `--prover=...` or remain explicit (`by test(...)` / `by check` / `by assume(...)`).

---

## 6. Interactions with Existing Language Features

| Feature | Interaction |
|---|---|
| **`extern "C"` & `cinclude`** | Refinements on `extern "C"` signatures (e.g., `fn write(fd: i32, buf: ptr const u8, n: Positive) -> isize`) are checked at Craft call sites and completely erased in the C ABI. `ghost` parameters are forbidden on `extern "C"` declarations. |
| **Generics & Monomorphisation** | Monomorphisation keys only on erased base types and `const` parameters, never on refinement predicates or `ghost` indices — zero code bloat from refined types. |
| **`pragma(dynamic)` / `std/vm`** | Refinement annotations in dynamic mode act as runtime checked assertions (matching `spec/proposals/std-vm.md` §4). |
| **Error Codes (`spec/language.md` §15.2)** | Reuse existing proof/contract diagnostic codes (`E700`–`E7xx`) for undischarged refinements and ghost non-interference errors; no new ad-hoc codes outside the spec table. |

---

## 7. Staged Implementation Plan

1. **Stage 1 — Tier 1 Refinement Types (Parameters, Returns, Locals):**
   - Parse `{ ident : Type | Expr }` and value-parameterized refinement `type` aliases (`syntax/parse_type.c`, `syntax/parse_item.c`).
   - Resolve & type-check predicates in `sema/`; lower parameter/return refinements into existing `requires`/`ensures` obligations.
   - Path-sensitive obligation checking in `src/proof/` + erasure before `sir/`.
   - Feed proven refinement facts into `src/sir/bounds.c` (`PJF_UNCHECKED` + div/shift check elision).
2. **Stage 2 — Struct Invariants (`where` on `struct`) & `^` Borrow Rules:**
   - Enforce invariants on construction and `^S` mutation exit points; enforce invariance of `^{ x: T | P(x) }`.
3. **Stage 3 — Tier 2 `ghost` Parameters, Fields, Locals & `prop(P)` Witnesses:**
   - Enforce non-interference (`ghost` cannot flow to runtime), purity/termination, and complete erasure before lowering.
   - Canonical linear arithmetic normalization for `Vec(T, n + m)` equality.
4. **Stage 4 — Optional External Prover Bridge (`--prover=`):**
   - SMT-LIB2 exporter from `--emit-core` + `--proof-cache` integration, keeping the built-in judge as default.

---

## 8. Open Questions

1. **Syntax for refinement types:** Is `{ x: T | P(x) }` unambiguous with block/struct-literal syntax in all type positions? (In type position, `{` currently never starts a type in `spec/grammar.md`, so `{ ident : type | expr }` is LL(1)-unambiguous.)
2. **Checked narrowing sugar:** Should `x as NonZero` (or `NonZero.check(x)`) be standard library sugar returning `Option(NonZero)` / `Result(NonZero, ...)` so users can narrow runtime values ergonomically without writing manual `if` guards?
3. **Overflow semantics in refinement predicates:** Should arithmetic inside `{ x: i32 | ... }` use mathematical integers (matching `spec/language.md` §13 `law`/`requires` semantics) or fixed-width `i32` arithmetic? Recommendation: mathematical integers, consistent with existing M7 contracts.
