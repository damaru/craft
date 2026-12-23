# Proposal: User-Extensible `derive(...)` and Item Attribute Macros

Status: **Adopted and implemented**: `derive(...)` attributes, attached `path!(...)` item macros, `std/meta` item/type-parameter inspection, generic struct/enum expansions, and the `std/derive.craft` suite (`Eq`, `PartialEq`, `Hash`, `Format`/`Debug`/`Display`, `Clone`, `Default`).
Amends/relates: `spec/grammar.md` §2.1, `spec/language.md` §3.1, §3.5, §5.6–§5.11, `spec/lib/meta.md`, `compiler/src/ct/`, `compiler/std/derive.craft` (new).
Motivation: `pragma(...)` is intentionally a closed compiler-only list (`packed`, `align`, `dynamic`, `non_exhaustive`, `no_copy`, `may_dangle`). Users currently have no ergonomic way to attach user-defined `derive` generators (`Eq`, `Hash`, `Debug`, `Clone`, serialization) or item-transforming macros (`trace`, `route`, `bench`) directly to `struct`, `enum`, or `fn` declarations without repeating boilerplate or manually invoking macros below every type.

---

## 1. Problem

Craft already has almost all the machinery needed for compile-time code generation:
- Item-level `comptime fn` / `macro` calls (`my_gen(Point);`) that emit one or more items (`-> item` / `-> items`),
- Typed reflection (`meta.fields_of(T)`, `meta.variants_of(T)`, `meta.params_of(f)`, `meta.type_name(T)`),
- Hygiene-preserving token construction (`quote { ... }`, `meta.Tokens`, `meta.block!`), and
- Token-tree macro call sugar (`callee!(...)`).

What is missing is **item-attached invocation**:

1. **Deriving requirements is verbose and disconnected from the type declaration.**  
   Writing `implement Eq(Point)`, `implement Hash(Point)`, `implement Display(Point)` by hand for every struct/enum is repetitive, and even with an item-level macro call `derive_eq(Point);` below the struct, the annotations are visually detached from the declaration and require repeating the type name (and generic parameters).
2. **No way to wrap or transform a `fn` / `struct` in place.**  
   Patterns like instrumentation (`trace`), HTTP route registration (`route`), FFI marshaling, or custom test harnesses currently require either wrapping the entire item inside a giant `macro_call! { pub fn foo() { ... } }` block (harming indentation, diffs, and readability) or hand-written boilerplate.
3. **No `@` punctuator.**  
   Per `spec/proposals/grammar-simplification.md`, `@` is being retired. Item attributes should fit Craft's existing `pragma(...)` and `callee!(...)` syntax cleanly without introducing `@` or `#[...]`.

---

## 2. Design Overview: Two Composable Layers

Rather than conflating read-only derivation with arbitrary AST rewriting, this proposal defines **two clean, orthogonal mechanisms** with zero new punctuators:

1. **`derive(M1, M2, ...)` (Additive, Type-Driven):**  
   Attached to a `struct` or `enum`. Keeps the target declaration **untouched** and invokes each `Mi` as an ordinary `comptime fn(T: type) -> items` using Craft's existing typed reflection (`meta.fields_of(T)`, `meta.variants_of(T)`).
2. **`path!(args)` Item Attribute Macro (Transforming, Syntax-Driven):**  
   Attached to any item (`struct`, `enum`, `union`, `fn`, `const`, `type`). Passes the item's syntax (`target: item`) to the macro and replaces the item with the macro's returned `item` / `items`.

`pragma(...)` remains strictly reserved for built-in compiler directives (`packed`, `align`, `dynamic`, etc.).

---

## 3. Layer 1 — `derive(...)` (Type-Driven Additive Macros)

### 3.1 Syntax

```ebnf
item        = { item_attr } item_body ;
item_attr   = item_pragma
            | derive_attr
            | macro_attr ;

derive_attr = "derive" "(" path { "," path } [ "," ] ")" ;   (* contextual word "derive", no ";" *)
```

Example:

```craft
use d = include(std/derive.craft);

derive(d.Eq, d.Hash, d.Debug)
pub struct Point {
    pub x: i32,
    pub y: i32,
}
```

User-defined derive macros work identically — no special registration or compiler plugin is needed:

```craft
// user_json.craft
use meta = include(std/meta.craft);

pub macro ToJson(T: type) -> items {
    var body = meta.Tokens.new();
    for f in meta.fields_of(T) {
        // emit JSON field encoding using f.name and f.ty
        ...
    }
    return quote {
        pub fn $T.to_json(self: &$T) -> String {
            ...
        }
    };
}
```

```craft
// main.craft
use uj = include("user_json.craft");

derive(uj.ToJson)
pub struct User {
    pub id: u64,
    pub name: String,
}
```

### 3.2 Semantics & Desugaring

`derive(M1, M2, ...)` is valid only on `struct_decl` and `enum_decl` (error `E601` on other items).

For a non-generic declaration `pub struct S { ... }`, `derive(M1, M2)` desugars directly to:

```craft
pub struct S { ... }
M1(S);
M2(S);
```

For a generic declaration `pub struct Pair(A: type, B: type) { ... }`:
- `M1` receives `Pair` as a generic type constructor (`meta.type_params_of(Pair)`, `meta.fields_of(Pair)`), and generates a generic `implement (A: type, B: type) Eq(Pair(A, B)) where Eq(A), Eq(B) { ... }`.
- Because `S` itself is **never modified** by `derive(...)`:
  - Multiple derives are completely **order-independent** with respect to the type's layout and fields.
  - `pragma(packed)` / `pragma(align(N))` interact predictably because layout pragmas apply to `S` before derives inspect `S`.
  - Every `derive` macro can use full **typed** `std/meta` reflection rather than re-parsing raw tokens.

### 3.3 Standard Derive Suite (`std/derive.craft`)

A standard library module `compiler/std/derive.craft` provides the common derives implemented purely in Craft using `std/meta` + `meta.Tokens`:
- `derive.Eq` — structural `implement Eq(T)` (field-wise / variant-wise equality).
- `derive.Hash` — structural `implement Hash(T)` using `std/hash`.
- `derive.Debug` / `derive.Display` — structural formatting (`Point { x: 1, y: 2 }`).
- `derive.Clone` — structural deep clone for non-`Copy` types.
- `derive.Default` — default-initialized struct/enum construction.

---

## 4. Layer 2 — Attached Item Attribute Macros (`path!(...)`)

### 4.1 Syntax

```ebnf
macro_attr = path "!" "(" [ arg_list ] ")"           (* no trailing ";": attaches to next item *)
           | path "!" "{" token_tree "}"
           | path "!" "[" token_tree "]" ;
```

**Disambiguation (LL(1), zero ambiguity):**
- An existing standalone item-level macro call ends with `;` (`my_macro!(foo);`).
- An attached `macro_attr` has **no `;`** and is followed by another `item_attr` or `item_body`.

Example — wrapping a function with tracing:

```craft
use obs = include("obs.craft");

obs.trace!("http.handle")
pub fn handle_request(req: &Req) -> Resp {
    return route(req);
}
```

Macro definition:

```craft
// obs.craft
use meta = include(std/meta.craft);

pub macro trace(label: expr, target: item) -> item {
    const name = meta.item_name(target);
    const body = meta.fn_body(target);
    // rebuild fn with entry/exit tracing around `body`
    ...
}
```

### 4.2 Semantics & Expansion Order

1. **Desugaring:**  
   `M!(a1, a2)` attached to `ITEM` desugars to the item-level expansion call:
   ```craft
   M(a1, a2, quote { ITEM });
   ```
   (Passing `quote { ITEM }` as the **final** `target: item` argument, with the caller's hygiene origin preserved!)
2. **Stacking order (inner-to-outer / bottom-to-top):**
   ```craft
   outer!(1)
   inner!(2)
   pub fn f() { ... }
   ```
   expands `inner!(2, quote { pub fn f() { ... } })` first, then passes the resulting `item` to `outer!(1, ...)`.
   If `derive(...)` is combined with a transforming `macro_attr` on a `struct`/`enum`, transforming `macro_attr`s run **first** (so `derive(...)` sees the final generated struct/enum).
3. **Budget & Determinism:**  
   Every expansion counts against `--fuel` (`E600`), `--ct-eval-depth` (`E602`), and `--ct-nodes` (`E617`) identically to existing `comptime fn` expansions.
4. **Hygiene:**  
   `target` carries the call-site hygiene origin; names introduced by the macro body resolve at the macro's definition site (standard Craft hygiene, `spec/language.md` §5.11).

---

## 5. Supporting `std/meta` Inspection Helpers

To make Layer 2 (`target: item`) ergonomic without raw token hacking, add a small set of read-only item-inspection intrinsics to `std/meta`:
- `meta.item_name(it: item) -> token` — identifier token of a `fn`/`struct`/`enum`/`const`/`type`.
- `meta.item_vis(it: item) -> Vis` — `Public` / `Private`.
- `meta.fn_params(it: item) -> []ParamTok` — parameter names and type tokens of a `fn` item.
- `meta.fn_ret(it: item) -> token` — return type token of a `fn` item.
- `meta.fn_body(it: item) -> token` — body block token of a `fn` item.

*(Layer 1 `derive(...)` needs none of these — it already works with `meta.fields_of(T)` and `meta.variants_of(T)` today!)*

---

## 6. Interactions with Existing Language Features

- **`pragma(...)`:** Unchanged. Compiler pragmas (`pragma(packed)`, `pragma(align(N))`, `pragma(non_exhaustive)`) remain distinct from user `derive(...)` and `path!(...)`.
- **`.crafti` interfaces & incremental builds:** Expansion happens in M2 (`expand_call.c`), so the `.crafti` interface records the **expanded** public items and records the dependency on the macro's defining unit (already tracked by `sema/build_order.c` staleness).
- **`--dump-expanded`:** Shows the exact expanded `implement` blocks and transformed items for debugging and inspection.
- **No `unsafe` smuggling:** A `derive` or `macro_attr` cannot silently inject `unsafe` into a caller without the macro itself containing an explicit `unsafe { ... }` block (standard Craft safety-provenance hygiene).

---

## 7. Staged Delivery Plan

1. **Stage 1 — `derive(...)` + `std/derive.craft`:**
   - Parse `derive(p1, p2, ...)` in `parse_item.c` and attach to `NK_STRUCT` / `NK_ENUM`.
   - Desugar in `sema/hir_build.c` / `ct/expand_call.c` to item-level `M(T)` calls immediately following the type declaration.
   - Implement `compiler/std/derive.craft` (`Eq`, `Hash`, `Debug`, `Clone`, `Default`) and conformance tests.
2. **Stage 2 — Attached `path!(...)` Item Attribute Macros:**
   - Parse non-semicolon `macro_attr` before items in `parse_item.c`.
   - Desugar inner-to-outer to `M(args..., quote { ITEM })` in `ct/expand_call.c`.
   - Add `meta.item_name`, `meta.fn_params`, `meta.fn_ret`, `meta.fn_body` to `std/meta` and `ct/meta_tok.c`.
3. **Stage 3 — Generic `derive` Ergonomics:**
   - Add `meta.type_params_of(T)` so generic structs/enums (`Pair(A, B)`) automatically emit `where R(A), R(B)` bounds in `std/derive.craft`.
