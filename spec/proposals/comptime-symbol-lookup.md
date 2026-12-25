# Proposal: Compile-Time Named Item Lookup (`meta.item_of`) for Macros and `comptime`

Status: **Adopted (core)** — `meta.item_of` implemented for local, forward, imported, generic, extern, and type-associated items.
Amends/relates: `spec/language.md` §§2.1–2.2, 3.1–3.5, 5.10–5.11, 13; `spec/lib/meta.md` §§5.6–5.10; `spec/proposals/item-and-derive-macros.md`; `spec/proposals/meta-tokens-sequence-builder.md`; `spec/proposals/comptime-std-and-capabilities.md`.
Affected implementation areas (names indicative): parser/interface serialization, semantic item tables, `compiler/src/ct/`, `compiler/std/meta.craft`, build dependency tracking.

---

## 1. Summary

Today `std/meta` can inspect a function's declaration only when the function is
passed directly as the `target: item` of an **attached item macro**:

```craft
use m = include(./kernel_macro.craft);

m.compile!()
pub fn add(a: f32, b: f32) -> f32 { return a + b; }
```

A `comptime fn` cannot ask for the declaration of a named function or other
item:

```craft
comptime fn compile(target: expr) -> token {
    // target is only the expression syntax `add`; no API yields `add`'s
    // parameters/body/return tokens here.
}
fn add(a: f32, b: f32) -> f32 { return a + b; }
compile(add);
```

`meta.text_of(target)` yields only the caller text `"add"`. There is no way to
resolve the name to its declaration, inspect its parameters/return/body, or
generate source/metadata from a post-declaration call. The workaround —
requiring an attached macro and generating replacement items — cannot express
`compile(add)` / `code2json(add)` style generators and forces awkward
same-name/macro-generation constraints.

This proposal adds **compile-time lookup of named items**:

```craft
pub comptime fn item_of(target: expr) -> Option(item);
```

With it, any ordinary `comptime fn` or macro can obtain the declaration syntax
of a visible named function/item and inspect it with the existing `std/meta`
queries:

```craft
use meta = include(std/meta.craft);

pub comptime fn compile(target: expr) -> token {
    const it = match meta.item_of(target) {
        Some(it) => { it }
        None => { error("compile expects a named item"); }
    };
    const body = meta.fn_body(it);
    ...
    return quote { ... generated items ... };
}

pub comptime fn code2json(target: expr) -> str(static) {
    const it = match meta.item_of(target) {
        Some(it) => { it }
        None => { error("code2json expects a named item"); }
    };
    var out: str(static) = "";
    // use item_name, fn_params, fn_ret, fn_body, children, token_kind, text_of...
    return out;
}

fn add(a: f32, b: f32) -> f32 { return a + b; }

compile(add);                       // item-level generated code
const add_json: str = code2json(add); // compile-time materialized string
```

No new parser syntax is required for the call itself; the new capability is
lookup/resolution of an item name passed as unevaluated expression syntax to a
`comptime fn`.

---

## 2. Goals

1. `meta.item_of(target)` resolves a named top-level item (function, struct,
   enum, union, type alias, `const`) **in the caller's scope** without
   evaluating the named function or producing a runtime function value.
2. The result is the same declaration representation already passed to
   attached item macros as `target: item`; existing `std/meta` queries
   (`item_name`, `item_vis`, `fn_params`, `fn_ret`, `fn_body`, `text_of`,
   `children`, `token_kind`, `ident_text`, etc.) work on it.
3. Named functions/items can be looked up in:
   - the current unit (declared before the call site),
   - imported modules through normal `use ... = include(...)` aliases and
     qualified paths,
   - later, type-associated items and protocol/implementation methods where
     unambiguous.
4. `compile(add)` and `code2json(add)` become expressible as ordinary
   `comptime fn` calls in item/expression positions, including with the
   generated generator workflow (a compile-time function builds source strings
   or expands generated items; the compiled generator/performed artifact then
   performs runtime I/O or execution as normal).
5. Result syntax retains definition-site provenance, hygiene, visibility, and
   safety context; lookup cannot bypass visibility, grant `unsafe`, or read
   non-Craft/foreign bodies.
6. Lookup works with incremental compilation and separate `.crafti` units
   deterministically.

## 3. Non-goals

- No runtime/reflection access to function bodies. `item` remains a
  compile-time-only value (`E608` outside compile-time code).
- No lookup of local variables, parameters, loop bindings, fields, tuple
  elements, closures, or arbitrary expression values as items. Non-item paths
  yield `None` (see §4.3).
- No dynamic/eval-like execution of target functions. Function bodies are
  inspected as syntax, never run.
- No general decompiler for imported native C/C++/object code: an `extern "C"`
  or body-less declaration returns an item with no body; `fn_body` is empty.
- No stable full typed AST schema in this proposal. The available syntax view
  is the existing compiler syntax nodes/token tree and `std/meta` token queries.
  A future structured AST can build on the same item handle.
- No source fetching from outside the module graph; `meta.embed*`/filesystem
  remain the only file-reading mechanisms and do not substitute for symbol
  resolution.

---

## 4. Required API

### 4.1 `meta.item_of`

Add to `std/meta.craft`:

```craft
// Resolve an unevaluated path expression naming an in-scope item.
// Compile-time-only; returns the declaration item syntax.
pub comptime fn item_of(target: expr) -> Option(item);
```

`item` is the same compile-time-only syntax category already accepted by
`meta.item_name`, `meta.fn_params`, `meta.fn_ret`, `meta.fn_body`, etc. in
attached item macros.

### 4.2 Accepted target syntax

`target` is an unevaluated `expr` token supplied at the call site. It is
resolved by item name, not evaluated as a value:

```craft
meta.item_of(add)                 // local/unit item
meta.item_of(m.add)               // imported module alias item
meta.item_of(qualified_module.add) // module-qualified path
```

A target is accepted only if it is syntactically a **path**: one identifier
or a module-qualified identifier path (and, when extension §7.2 is implemented,
a type/protocol-qualified path). Calls, operators, literals, field accesses,
indexing, closures, and arbitrary expressions are not item paths.

### 4.3 Result semantics

| Target situation | Required result / diagnostic |
|---|---|
| Path resolves to exactly one visible item declaration (function, struct, enum, union, type alias, `const`, regardless of whether it has a body) | `Some(item)` |
| Path resolves to an item that is a generic declaration (`fn f(T: type)` / generic type) | `Some(item)` — the declared syntax, not an instantiation/monomorphisation |
| Path resolves to a function declared later in the same unit than the call site | `Some(item)` — resolved uniformly from the parsed unit AST across both item-expansion and `const`-initializer phases (never observing a partially built item); cyclic self-expansion is rejected with `E606` |
| Target is syntactically not a path (literal, arithmetic, call, field, index, closure, block) | `None` |
| Target is a path that resolves to a local binding, parameter, loop variable, field, tuple element, primitive type (`i32`, `bool`, `str`, ...), or other non-item value/name | `None` |
| Name cannot be resolved at all (unknown identifier / unknown module alias) | Normal unresolved-name error (`E200`) at the call site; not silent `None` |
| Path is ambiguous between multiple imported/defined items, or has too many segments | Normal ambiguity/resolution diagnostic (`E200`/existing) |
| Item exists but is not visible from the call site (private item in another unit) | Normal visibility error (`E204`/existing); never leaks private declaration tokens |
| Target names a prelude intrinsic/builtin with no user declaration | `None` (or implementation-defined non-item result); it must not synthesize a fake source body |
| Target names an `extern "C"`/body-less declaration | `Some(item)`; `meta.fn_body` returns the empty token as in existing attached-macro behavior |
| Only one of multiple overload-like/associated candidates matches | `Some(item)`; if ambiguous, normal ambiguity diagnostic |

`None` is reserved for syntactically valid paths/expressions that simply do
not denote an in-scope item; name-resolution errors remain errors so typos and
visibility mistakes are not silently converted to `None`.

### 4.4 Existing inspection API applied to the result

No new token/AST container is required. The returned `item` supports the
existing and proposed item queries:

- `meta.item_name(it) -> token` — declared identifier
- `meta.item_vis(it) -> Vis` — `Public` / `Private`
- `meta.fn_params(it) -> []ParamTok` — name and type token per parameter
- `meta.fn_ret(it) -> token` — return-type syntax
- `meta.fn_body(it) -> token` — body block token (`Cat.Block`), or empty token
  for a body-less/extern declaration
- `meta.text_of(it)` / `meta.text_of(body)` — normalized declaration/body text
- `meta.children(t)` / `meta.token_kind(t)` / `meta.ident_text(t)` /
  `meta.literal_text(t)` — read-only token-tree traversal

The syntax view MUST preserve:
- original declaration order and grouping/parentheses (not flattened source
  text only);
- source spans of tokens (file/line/column, comments removed per `text_of`);
- definition-unit identity and hygiene/provenance;
- enough structure to distinguish parameter names/types, return type, body
  statements, nested groups, literals, identifiers, and keywords.

`meta.fn_*` queries on a non-function item report the existing reflection
misuse diagnostic (`E607`), matching attached macros.

### 4.5 Acceptable use positions

`meta.item_of` is a normal `comptime fn` intrinsic and may be called wherever
compile-time functions are evaluated:

- inside the body of a `comptime fn` / `macro`;
- directly in a compile-time expression / `const` initializer;
- during item/statement-level macro expansion.

The outer helper (`compile`, `code2json`, etc.) determines its own expansion
category:

- `compile(add);` at item/statement position requires `compile` to return an
  item/statement/token expansion per existing `comptime fn` rules; target
  `add` is not evaluated before `compile` runs.
- `code2json(add)` returning `str(static)` may initialize a compile-time/static
  binding such as `const add_json: str = code2json(add);` (or a `var`
  initializer where compile-time initializers are allowed). It must not require
  the target function to have a runtime function value, and must not execute
  it.

Argument syntax passed to a `comptime fn` remains unevaluated (existing §3.5
rule); implementations MUST NOT force type-checking/evaluation of `add` as a
call or runtime value merely to obtain its tokens.

---

## 5. Resolution, scope, and ordering requirements

### 5.1 Scope of resolution

`meta.item_of(target)` resolves `target` according to the **provenance of the
target tokens**:

- If `target` tokens came from the caller (normal argument syntax), resolve in
  the **caller's** lexical/module scope, including the caller's `use` imports,
  module aliases, prelude, and current-unit declarations.
- If `target` tokens were written inside a macro via `quote`/`meta.parse`, or
  are otherwise macro-origin, resolve in the **macro definition site** using
  normal Craft hygiene rules.
- Resolve module identities by canonical module identity (not path spelling or
  import alias spelling). Aliases in the token's scope map to the same item.

This mirrors existing token-origin scope rules (`meta.type_of`/`eval` scope
rules) and prevents a helper macro from accidentally resolving a caller local
name in the wrong scope or leaking private macro-unit items.

### 5.2 Visibility

- A `pub` item of an imported module is inspectable subject to normal
  visibility.
- A private item is inspectable only from within its defining unit (or a
  permitted child/included context per Craft visibility rules).
- Lookup MUST enforce the same visibility rules as name resolution; a macro
  cannot use `meta.item_of` to inspect an inaccessible private item from
  another unit.

### 5.3 Source order and forward references

- In the current unit, an item is visible to compile-time lookup once its
  declaration has been parsed and entered in the unit's item table at or
  before the evaluation point (consistent with `meta` type-reflection rules).
- Imported items are available from the imported unit's interface.
- A forward reference to a later declaration in the same unit MUST either:
  - resolve once the complete declaration is available if the implementation
    can do so deterministically, or
  - produce a deterministic diagnostic naming the forward reference.
  It MUST NOT return `Some` with an incomplete/empty body or `None`.
- Self-reference during an item's own attached macro expansion or during the
  item's own generated syntax is a cycle diagnostic (`E606` or dedicated
  equivalent), naming the expansion/item cycle.

### 5.4 Generated and expanded items

- Items produced by an earlier completed macro expansion in source order are
  visible to later lookup exactly like source declarations (subject to
  visibility).
- Lookup MUST observe the expanded item result, not a pre-expansion template
  or private hygiene placeholder unless the name is actually caller-visible
  via `meta.ident` splice rules.
- Looking up an item currently being generated by the enclosing expansion is a
  cycle error.

### 5.5 No extra evaluation or effects

- Resolution and syntax inspection have no runtime side effects, do not invoke
  the target function, do not initialize target `const`s, and do not emit code
  for the target beyond its normal compilation.
- Syntax inspection never grants `unsafe` to caller code. Returned/spliced
  tokens keep the safety context and hygiene origin of their definition site;
  standard quote/splice rules apply when a macro emits derived code.
- **Cross-unit splicing vs. visibility**: inspecting an imported `pub fn`'s
  body tokens is allowed, but splicing those tokens into a generated item in
  another unit still enforces normal visibility (`E204`) on any private helpers
  referenced in the body — lookup cannot be used to call private functions of
  another unit.

### 5.6 Fuel and expansion budgets

- `item_of` charges compile-time fuel for the lookup and path resolution.
- Materializing/inspecting tokens charges the existing token/node budgets
  (`--ct-nodes`, `--fuel`, E600/E617) in line with other syntax queries.
- Repeated lookup of the same item within one evaluation may be cached for
  performance without changing semantics; caches are per-compilation and
  deterministic.

---

## 6. Interface and incremental-build requirements

This is the main compiler-architecture work beyond adding a `std/meta`
intrinsic.

### 6.1 Declaration syntax & `.crafti` separation

To preserve Craft's fast, signature-only incremental compilation and keep
`.crafti` files compact, normal `.crafti` interfaces do **not** embed every
public function's full body tokens into the general ABI hash (which would
invalidate all downstream importers on any implementation-only edit).

Instead:
- When the defining unit's source is loaded in the module graph (the normal
  compile/check path), `meta.item_of` hydrates the declaration AST directly
  from the defining module's parsed `NK_FILE` AST (`m->unit->ast`), while
  content-addressed cache keys (`iface_cache_key`) already include direct
  import source hashes so edits to an inspected dependency's body invalidate
  the importer automatically.
- For precompiled/source-less `.crafti` distributions (future phase), optional
  body snapshots and per-item body digests are stored in a dedicated interface
  section so only importers that actually call `meta.item_of` depend on the
  target's body digest.

### 6.2 Staleness and incremental correctness

- An importer that calls `meta.item_of` and inspects an item records a
  dependency on that item's declaration/body digest (or the containing
  interface's relevant hash).
- Changing the target function's body, parameters, return type, visibility, or
  declaration ordering MUST invalidate and re-expand the importer; generated
  outputs must not remain stale.
- The build cache key/interface hash must include the serialized syntax form
  and its digest so cross-unit lookups are deterministic and identical between
  cold and incremental builds.
- Precompiled `.crafti` interfaces containing declaration syntax must support
  lookup without requiring original source files at the call site; if syntax
  is absent (older/incompatible interface), the compiler MUST rebuild the
  defining unit from source or issue a clear stale-interface diagnostic, never
  return a guessed/empty item.

### 6.3 Canonical module identity

- Lookup/resolution uses the canonical module identity rules of Craft
  (relative imports, `./`, `../`, `-I` roots). Two spellings of the same module
  resolve to the same item, and two distinct modules never collide by short
  name.
- Serialized interface records preserve module identity/hygiene origins so a
  `m.add` path from another unit refers to the exact same declaration tokens as
  an attached macro on `add`.

---

## 7. Resolution extensions

### 7.1 Generic items (required compatibility)

**MUST** return the declared generic item syntax without instantiating or
substituting type arguments. Parameter/type-parameter tokens are available
through the syntax view (and future typed queries such as `fn_type_params` may
be added; absence of such a query does not block inspecting the declaration
token stream).

### 7.2 Type-associated and protocol items (implementation phase)

**SHOULD** support qualified paths naming unique associated functions/methods
and protocol/implementation items when name resolution can identify a single
declaration (`Foo.bar` vs `module.bar`, distinguished by resolving the base
segment as a type vs. module alias). Resolution follows normal visibility, impl
lookup, and ambiguity rules; ambiguity is an error.

### 7.3 Imported re-exports / aliases (required compatibility)

If an item is visible through a `use` alias, module re-export, or imported
alias, `meta.item_of(alias)` resolves to the original declaration and
preserves its definition-unit hygiene, while caller path resolution uses the
alias's visibility.

---

## 8. Diagnostics and error requirements

All lookup diagnostics include both the lookup call site (with expansion trail)
and, when known, the target declaration site.

| Condition | Required behavior |
|---|---|
| Unknown identifier/module path | Normal unresolved-name error at call site |
| Inaccessible private item | Normal visibility error; declaration tokens not exposed |
| Ambiguous path/multiple candidates | Normal ambiguity error listing candidates |
| Forward reference not resolvable at this phase | Deterministic diagnostic naming target and declaration position, or successful resolution when implementation supports it; never partial item |
| Lookup of item currently being generated / cyclic expansion | Cycle error naming expansion/item chain |
| Non-path expression / non-item binding | `None` from `item_of`; caller decides error |
| `meta.fn_params`/`fn_ret`/`fn_body` on non-function | Existing `E607` reflection misuse |
| Target function/body changed but importer cached | Stale interface rebuild; never stale source output |
| Syntax missing from old interface/source unavailable | Explicit stale/interface diagnostic; no guess |
| Budget exhaustion constructing/reading tokens | Existing `E600`/`E617` behavior |

New diagnostic codes may be allocated if existing codes cannot express
forward-reference/cycle/unsupported-qualified lookup; any new `E6xx` code MUST
be added to `spec/language.md` §15.2 and `compiler/src/base/codes.h` before use.

---

## 9. Safety, determinism, and security requirements

- `meta.item_of` returns a compile-time-only value; runtime use is `E608` and
  emits no data/pointers into the binary except materialized constants
  explicitly returned by the comptime function.
- The feature performs no I/O, environment access, filesystem search, clock
  read, or network access. It only queries the compiler's loaded module/item
  graph and interfaces.
- It grants no new `unsafe` capability and cannot expose foreign native
  bodies/headers not already modelled as Craft declarations.
- Serialization of syntax and generated output is deterministic: same source,
  flags, module graph, and interface versions produce byte-identical token
  views/derived strings across cold/repeated builds.
- Privacy/visibility is enforced before syntax is returned; private bodies of
  other units must not leak through errors or generated output.
- Interface syntax snapshots should be bounded by normal source/interface size
  controls; build tools can inspect interface sizes and choose to rebuild from
  source if configured.

---

## 10. Interaction with existing features

- **Attached item macros (`target: item`)**: unchanged. The `target` value
  they already receive is the same representation returned by `item_of`; all
  existing item-reflection queries apply identically.
- **`derive(...)` / macro attributes**: unchanged; macros may now call
  `meta.item_of` on named items in the caller scope for composition, but cannot
  bypass hygiene/visibility.
- **`quote`, `meta.parse`, `meta.Tokens`**: returned declaration tokens can be
  inspected, spliced into generated syntax, and serialized; existing hygiene
  and safety provenance rules apply. `meta.parse` continues to give private
  hygiene names; `meta.ident` remains the way to create caller-visible names.
- **`meta.text_of`**: remains normalized source text; `item_of` supplies the
  missing symbol-to-declaration step, so callers no longer need to guess source
  files or parse arbitrary text to recover bodies.
- **Compile-time capabilities/VM proposals**: item lookup is a pure compiler
  query and does not require filesystem/OS capabilities or the full CT VM.
- **`.crafti` modules**: interfaces now carry declaration syntax/digests for
  inspectable public items; this is an interface format version change.
- **`--dump-expanded` / build reports**: may include resolved item identities
  and syntax-snapshot digests for reproducibility/debugging.

---

## 11. Acceptance criteria and required tests

Implementation is accepted when all of the following pass (paths indicative):

1. **Named function lookup and compile macro**
   ```craft
   use meta = include(std/meta.craft);

   pub comptime fn compile(target: expr) -> token {
       const it = match meta.item_of(target) {
           Some(it) => { it }
           None => { error("compile expects a named item"); }
       };
       const nm = meta.ident_text(meta.item_name(it));
       // inspect fn_params / fn_ret / fn_body and emit generated items
       ...
   }

   pub fn add(a: f32, b: f32) -> f32 { return a + b; }
   compile(add);
   ```
   Test: generated items compile and run; params/return/body match `add`.

2. **String/JSON generator in compile-time expression**
   ```craft
   pub comptime fn code2json(target: expr) -> str(static) { ... }
   pub fn add(a: f32, b: f32) -> f32 { return a + b; }
   const add_json: str = code2json(add);
   ```
   Test: exact deterministic JSON string containing params/return/body token
   data; materialized static string is available at runtime; no execution of
   `add` occurs.

3. **Resolution table tests**:
   - local named fn/const/struct/enum/type alias -> `Some`;
   - imported pub fn via `use m = include(...)`, `m.add`; alias and canonical
     identity;
   - private imported item -> visibility error, no leak;
   - local variable/parameter/field/non-path -> `None`;
   - unknown name -> E200; ambiguous path -> error;
   - forward reference behaves deterministically (accepted resolution or clear
     diagnostic), never partial item;
   - extern/body-less fn -> `Some` with empty body;
   - generic fn -> `Some` declared tokens, no instantiation.

4. **Hygiene/safety tests**:
   - caller scope alias resolution vs macro-origin lookup;
   - generated names follow `meta.ident` hygiene rules;
   - lookup/splicing cannot grant `unsafe` to caller code;
   - diagnostics point at target declaration and expansion call site.

5. **Incremental/build tests**:
   - change imported function body/params -> importer re-expands and generated
     output changes;
   - unchanged build output deterministic;
   - precompiled interface without syntax triggers rebuild/clear diagnostic;
   - two module spellings canonicalise to same item; separate module with same
     short name does not collide.

6. **Macro-developed kernel workflow**:
   - implement `compile(add)` (module-level generator/source string) using
     `item_of` + `fn_params`/`fn_body`; compose functions by invoking generated
     functions or inspecting named functions; no attached macro needed for the
     post-declaration call form.
   - preserve existing attached macro tests (`target: item`) unchanged.

7. **Budget/determinism**:
   - repeated/cold builds produce identical token text/digests;
   - fuel/node limits trigger clean errors;
   - interface serialization/deserialization round-trips declaration tokens
     with positions/hygiene/digests.

---

## 12. Alternatives considered

1. **Attached item macros only (`compile!()` before the function)** — works
   today but forces attribute placement, cannot support post-declaration
   `compile(add)` or expression use `code2json(add)`, and cannot inspect a
   function from another macro without being attached to that function.
2. **Read source file with `embed_str`/build tool and parse text** — breaks
   module graph/visibility, requires file-path knowledge, duplicates parser
   hygiene, and loses incremental dependency tracking; rejected.
3. **`meta.text_of(add)` + `meta.parse`** — yields only the identifier text
   `add`, not the declaration; parsing reconstructed source would lose
   definition-unit hygiene and exact compiler syntax.
4. **Runtime reflection / function pointers** — cannot provide compile-time
   syntax and would abandon compile-time-only safety/determinism; rejected.
5. **Full arbitrary AST/implementation-body reflection** — broader than
   needed and raises privacy/interface-size questions; start with named items'
   existing syntax view, typed AST as future layer.

---

## 13. Staged delivery plan

1. **Internals**: retain/hydrate declaration syntax in unit item metadata and
   `.crafti` interfaces with body digest; add `meta.item_of` intrinsic in
   `std/meta` resolution against caller-origin scope and item table; return
   existing item tokens.
2. **Basic workflows**: local and imported named functions/items; visibility,
   aliases, diagnostics; `compile(add)` and `code2json(add)` examples/tests;
   preserve attached macros.
3. **Incremental/engine correctness**: interface syntax serialization,
   dependency hashes/staleness, canonical module identity, generated-item
   ordering/cycle detection.
4. **Extensions**: generic declaration reflection helpers if needed,
   type-associated/protocol item lookup, richer deterministic diagnostics.
5. **Docs/tests**: amend `spec/lib/meta.md` §5.10/§5.11, language notes on
   item syntax lookup, conformance fixtures, interface format version note.

---

## 14. Open questions for adoption

- Exact interface-size policy for declaration/body token snapshots (compress vs
  source hash+embedded snapshot vs mandatory source).
- Whether forward references in the same unit should be supported generally or
  remain rejected for deterministic expansion order.
- Whether `item_of` returns `Option(item)` or a direct `item` with a separate
  `try_item_of`; the `Option` surface above is the proposed default.
- How much typed AST (rather than token-tree view) should be exposed in the
  first version; the requirement here only mandates the existing syntax-item
  view.
- Whether associated/protocol lookup is part of the first conformance gate or
  a follow-up; core named module-level functions are required first.
