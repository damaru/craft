# Proposal: Struct Field Defaults & Shorthand Initialization

Status: **Implemented** — shorthand initializers, per-field defaults, `..` default fill, and `..base` functional updates are implemented with cross-unit interface defaults and regression tests (`aggregates/ok_struct_defaults`, `modules/ok_struct_defaults_cross_unit`).
Amends/relates: `spec/grammar.md` §2.4 (`struct_decl`, `field_decl`), §2.8 (`struct_lit`), `spec/language.md` §4.3 (structs), `compiler/src/syntax/parse_item.c`, `compiler/src/syntax/parse_primary.c`, `compiler/src/sema/strukt.c`, `compiler/src/sir/build_agg.c`.
Motivation: Struct literals in Craft currently require repeating every field name (`Span { from: from, to: to }`) and manually initializing every field even when sensible zero/default values exist (e.g., configuration structs, HTTP options, ML activation buffers). Meanwhile, Craft *already* supports field shorthand in struct **patterns** (`struct_pattern`, `spec/grammar.md` §2.7). Adding field shorthand and field defaults to struct literals removes boilerplate while preserving Craft's explicitness, borrow rules, and privacy boundaries.

---

## 1. Field Shorthand (Punning) in Struct Literals

### 1.1 Syntax (`spec/grammar.md` §2.8)
Extend `field_init` so the `: expr` part is optional when the field name matches an in-scope variable:

```ebnf
field_init     = ident [ ":" expr ] ;
```

### 1.2 Semantics
- `Foo { x, y: 2 }` desugars in the parser/HIR builder to `Foo { x: x, y: 2 }`.
- Ownership, borrowing, and move semantics are identical to writing `x: x` explicitly (non-`Copy` locals move out of `x`).
- Mirrors `field_pattern = ident [ ":" pattern ] ;` already in `spec/grammar.md` §2.7.

---

## 2. Struct Field Default Values

### 2.1 Syntax (`spec/grammar.md` §2.4 & §2.8)
Allow an optional default initializer expression on any field of a `struct`:

```ebnf
field_decl     = [ "pub" ] [ "ghost" ] ident ":" type [ "=" expr ] ;
```

In struct literals, allow omitting fields that have defaults using an explicit trailing `..` (or omitting all fields when all have defaults):

```ebnf
struct_lit     = path "{" [ field_init_list ] "}" ;
field_init_list = field_init { "," field_init } [ "," [ ".." [ expr ] ] ]
                | ".." [ expr ] ;
```

Examples:
```craft
pub struct Options {
    pub case_insensitive: bool = false,
    pub dot_all: bool = false,
    pub multi_line: bool = false,
    pub max_steps: u64 = 20_000_000,
    pub max_groups: usize = 256,
}

// All defaults:
const o1 = Options { .. };

// Override only what differs:
const o2 = Options { case_insensitive: true, .. };

// Struct update from an existing value (functional update):
const o3 = Options { dot_all: true, ..o2 };
```

### 2.2 Why require `..` for partial defaults?
- Requiring `..` makes omitted fields **explicit at the call site**, preserving Craft's auditability: a reader immediately knows `Options { case_insensitive: true, .. }` fills the remaining fields from defaults rather than wondering whether `Options` only has one field.
- Calling `Options { case_insensitive: true }` *without* `..` continues to report missing fields (`E3xx`), preventing accidental omissions during struct refactors.
- *(Open alternative: allow `Options {}` without `..` when 100% of fields have defaults, similar to Blood/C++.)*

### 2.3 Default Expression Rules
1. **Type checking**: Each field default `= expr` is type-checked against the field's declared type at the struct's definition site (including generic type parameters `T` of the struct, e.g. `count: usize = 0`, `items: Vec(T) = Vec.new()`).
2. **Evaluation**:
   - Defaults are **evaluated freshly at each struct literal site** that omits the field (not shared as a static global), so owned/allocating defaults like `Vec.new()` or `String.new()` work safely without aliasing.
   - Evaluation order is **declaration order** for omitted fields (after any explicitly provided field expressions, which evaluate in source order).
3. **No self-reference**: A field default expression cannot reference other fields of the same struct (`E200`).
4. **Visibility & Privacy**:
   - Outside the defining unit, `S { pub_field: 1, .. }` is allowed **only if** every omitted private field has a default value!
   - If a struct has a private field *without* a default, external units still cannot construct it with a struct literal (`E204`), preserving constructor invariants.
   - `S { pub_field: 1, ..base }` (functional update) is allowed outside the defining unit only if all fields are `pub` (or within the defining unit), preventing silent moves of private fields.
5. **Interaction with Struct Invariants (`where <expr>;`)**:
   - After desugaring defaults into the struct literal, the proof engine checks the struct's `where` invariant against the resulting complete field values (including defaulted fields).
6. **Interaction with `extern "C"` / `pragma(repr(C))`**:
   - Field defaults are a Craft construction-site feature and have zero effect on C ABI layout (`sizeof` / `alignof` / field offsets are unchanged).

---

## 3. Implementation Notes

1. **Parser (`parse_item.c`, `parse_primary.c`)**:
   - `p_field_decl`: parse optional `= expr` into `field->b` (currently unused on `NK_FIELD`).
   - `p_struct_lit`: allow `ident` without `: expr` (desugar to `NK_IDENT(ident)`), and parse trailing `..` / `..expr` (`NF_STRUCT_DEFAULTS` / `lit->b = base_expr`).
2. **Sema (`strukt.c`, `hir_build_item.c`, `ty_elab.c`)**:
   - Store `HirExpr *default_expr` on field `HirDef`.
   - Type-check `default_expr` against the field's type in the struct's generic scope.
   - When checking `NK_STRUCT_LIT` with `..` (no base), fill every omitted field from `field->default_expr` (error if any omitted field has no default).
   - Serialize a `has_default` bit (and default expression AST for cross-unit `..` construction) in `.crafti` interfaces.
3. **SIR / Lowering**: Zero changes needed — defaults are fully desugared into explicit field initializers during HIR/typeck.
