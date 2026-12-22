# Proposal: `meta.Tokens` — Hygiene-Preserving Compile-Time Token Sequence Builder

Status: **Adopted and implemented** in `std/meta`, `compiler/src/ct/` and `std/io` (see `spec/lib/meta.md` §5.9).
Amends/relates: `spec/language.md` §5.6–§5.11 (compile-time functions, `quote`, splices, hygiene), `spec/lib/meta.md`, Q152, Q167, Q168.  
Motivation: `compiler/std/io.craft` (`println` / `print_args`), loop-based variadic & reflection code generation without recursive macro helpers or hygiene-erasing `meta.parse`.

---

## 1. Problem

Craft's compile-time metaprogramming supports `quote { ... }`, `$` splices, variadic rest parameters (`xs: ...expr`), `for` loops, and `std/meta` reflection (`fields_of`, `variants_of`, `params_of`). However, generating a variable-length sequence of syntax fragments in a loop is currently awkward or unsound:

1. **`meta.concat` + `meta.parse` erases hygiene and caller provenance.**  
   Per `spec/language.md` §5.11 and `spec/lib/meta.md`, `meta.parse(text, cat)` lexes and parses raw text with a fresh hygiene origin where free names resolve at the **macro's definition site**, not the caller's scope. Re-emitting a caller expression via `meta.text_of(arg)` fails:
   ```craft
   comptime fn p1(arg: expr) -> stmt {
       const txt: str(static) = meta.text_of(arg);
       return meta.parse(meta.concat("show(", txt, ");"), meta.Cat.Stmt);
   }
   fn main() -> i32 {
       const x: i32 = 42;
       p1(x); // E200: unresolved name 'x'
   }
   ```
   String construction also strips caller safety context (`unsafe` provenance) and source spans.

2. **Recursive macro helpers are required for variadic emission.**  
   To preserve caller hygiene, `std/io.craft` currently splits `println(xs: ...expr)` into a recursive helper `print_args(pn: token, first: expr, rest: ...expr) -> stmt` that peels off one argument per expansion step. This works, but:
   - Requires a separate helper function per expansion shape (or extra boilerplate flags).
   - Cannot easily express filtering (`if`), multi-accumulator generation (e.g., building both declarations and match arms in one pass over `meta.fields_of(T)`), or non-rest loops.
   - Consumes expansion depth proportional to argument count.

3. **No growable compile-time token container exists.**  
   Runtime `std/vec.Vec` uses heap allocation (`sc_rt_alloc`) and is unavailable in `comptime fn`. Fixed-size `[N]token` arrays require a statically known constant `N` and cannot grow dynamically across `if`/nested loops.

Meanwhile, the compiler's sequence splicer (`compiler/src/ct/splice_seq.c`) **already** splices sequences (`CV_SLICE` / `CV_ARRAY` / `CV_TUPLE` of `CV_TOKEN`) into statement lists, item lists, argument lists, match arms, struct fields, and parameter lists. The missing piece is a hygiene-preserving compile-time builder for such sequences.

---

## 2. Proposed API (`std/meta.craft`)

Add a compile-time-only opaque type `Tokens` and a `block` helper to `std/meta`:

```craft
// Compile-time-only growable sequence of hygiene-preserving syntax fragments.
pub struct Tokens;

pub comptime fn Tokens.new() -> Tokens;
pub comptime fn Tokens.push(self: ^Tokens, t: token) -> void;
pub comptime fn Tokens.extend(self: ^Tokens, other: Tokens) -> void;
pub comptime fn Tokens.len(self: &Tokens) -> usize;
pub comptime fn Tokens.is_empty(self: &Tokens) -> bool;
pub comptime fn Tokens.as_slice(self: &Tokens) -> []token;

// Wraps a quoted statement sequence in a lexical block (`PC_BLOCK`) without
// double braces.  Intended to be called with `f!{...}` sugar:
//   return meta.block! { var $pn = ...; $calls };
// (Declared as an intrinsic so it wraps `body` as `PC_BLOCK` directly while
// preserving `body`'s hygiene and avoiding any name clash with the `block`
// token-refinement type.)
pub comptime fn block(body: token) -> stmt;
```

### Key Properties
- **Compile-time only (`CT_ONLY`):** Like `token`, `expr`, `stmt`, and `type`, `Tokens` may only appear in `comptime fn` parameters, locals, and return types; using it in runtime code is a compile-time error (`E602`).
- **Directly spliceable:** A `Tokens` value `$ts` (or `$ts.as_slice()`) may be spliced anywhere a sequence splice is accepted by Q152 (`splice_seq.c`):
  - Statement lists inside blocks (`{ $calls }`)
  - Item lists at file/module scope (`$items`)
  - Comma-separated lists: call arguments (`f($args)`), type arguments, generic parameters, `where` constraints, struct field initializers, array/tuple elements, and `match` arms.
- **Empty sequences are valid:** Splicing an empty `Tokens` contributes 0 elements (e.g., 0 statements in a block, 0 items, or 0 arguments).

---

## 3. Semantics & Hygiene Rules

### 3.1 Eager Splice Capture Inside Loops
When a `quote { ... }` expression is evaluated inside a loop body:
```craft
var calls = meta.Tokens.new();
for x in xs {
    calls.push(quote { $pn.arg(&($x)); });
}
```
Each evaluation of `quote { ... }` eagerly resolves its splices (`$pn`, `$x`) against the **current loop iteration's** compile-time environment (`CtEnv`) and produces a `CV_TOKEN` value whose AST node (`Node *`) carries:
- The enclosing macro's definition-site hygiene and `HirScope *` on tokens written in the quote (`$pn` if bound to a macro-origin `quote { io_p }`, `.arg`, `&`).
- The caller's hygiene, scope, safety context, and original source span (`Pos`) on tokens coming from caller arguments (`$x`).

### 3.2 Per-Element Provenance Preservation on Final Splice
`Tokens` stores an ordered sequence of `CtVal` (`CV_TOKEN`) elements — **not** concatenated source text and **not** a flattened raw `Token[]` buffer.

When `$calls` is spliced into an outer `quote`:
- Each element retains its own stamped `Node *` (with mixed macro/caller hygiene intact).
- **Direct AST-node splicing invariant:** When an element `e` in a `Tokens` sequence already has a parsed, hygiene-stamped `Node *` whose category fits the target sequence position (e.g., `NK_STMT` in `CTSEQ_STMTS`, `NK_ITEM` in `CTSEQ_ITEMS`, `NK_EXPR` in `CTSEQ_ARGS`), the splicer MUST insert `e.node` directly rather than re-lexing `e` via `ct_lex_span`. Re-lexing a compound node would lose the distinction between macro-origin and caller-origin sub-nodes.
- If an element has no pre-parsed `Node *` (e.g., an unparsed token slice), the existing `splice_seq.c` category-directed parse applies with that element's own `OriginId` / `hyg`.
- Diagnostics on any spliced element continue to point to the original file, line, and column (`Pos`) of that element.

### 3.3 Fuel & Node Budget
- `Tokens.push` and `Tokens.extend` charge the existing compile-time fuel (`--fuel`) and expansion node budget (`--ct-nodes`) per pushed element.
- Exceeding either budget traps cleanly with `E600` (preventing runaway loops from exhausting compiler memory).

### 3.4 Grammar / Category Errors
- Splicing a `Tokens` value into a single-slot position that does not accept a sequence (e.g., as the condition of `if $ts { ... }` when `ts.len() != 1`) is `E605` (or `E604`), consistent with existing `[]token` sequence splices.
- Splicing a `Tokens` containing an element incompatible with the list position's grammar (e.g., an `item` inside a statement list where an item is invalid, or a `stmt` inside an expression argument list) reports `E605` naming the offending element index and its source location.

---

## 4. Examples

### 4.1 `std/io.craft` `println` / `eprintln` / `print` (No Recursion, No Double Braces)
```craft
comptime fn emit_print(is_err: bool, newline: bool, xs: ...expr) -> block {
    const pn: token = quote { io_p };
    var calls = meta.Tokens.new();
    for x in xs {
        calls.push(quote { $pn.arg(&($x)); });
    }
    return meta.block! {
        var $pn = Printer.begin($is_err);
        $calls
        const _ = $pn.end($newline);
    };
}

pub comptime fn println(xs: ...expr) -> stmt {
    return emit_print(false, true, $xs);
}
```
- Eliminates `print_args` recursion across `print`, `println`, `eprint`, `eprintln`, `try_print`, and `try_println`.
- Eliminates `quote { { ... } }` double-brace boilerplate using existing `f!{...}` sugar (`meta.block! { ... }`, or `block! { ... }` if also re-exported / imported).
- Handles `xs.len == 0` uniformly without a separate branch.
- Preserves caller hygiene for arbitrary expressions (`println("x =", x + 1)`).

### 4.2 Reflection-Driven Code Generation (`meta.fields_of`)
```craft
comptime fn derive_debug_fields(T: type, self_tok: ident, f_tok: ident) -> block {
    var stmts = meta.Tokens.new();
    for fld in meta.fields_of(T) {
        if fld.is_pub {
            const fname: ident = fld.id;
            const label: str(static) = fld.name;
            stmts.push(quote {
                $f_tok.write_str($label)?;
                $f_tok.write_str("=")?;
                $self_tok.$fname.fmt($f_tok)?;
            });
        }
    }
    return meta.block! { $stmts };
}
```

---

## 5. Compiler Implementation Sketch

1. **`compiler/std/meta.craft`**: Declare `pub struct Tokens;` (marked `CT_ONLY` in `sema/prelude.c`) and the 6 intrinsic methods (`Tokens.new`, `push`, `extend`, `len`, `is_empty`, `as_slice`).
2. **`compiler/src/ct/value.h`**: Add `CV_TOKBUF` (or mutable arena-backed `CtTokBuf { const CtVal **v; size_t n, cap; }`) to `CtKind` / `CtVal`.
3. **`compiler/src/ct/meta_tok.c`**: Register `std/meta` intrinsics for `Tokens.{new, push, extend, len, is_empty, as_slice}`, charging fuel and `--ct-nodes` on `push`/`extend`.
4. **`compiler/src/ct/interp_expr.c`**: Ensure `quote { ... }` inside a loop eagerly binds `$` splices from the active `CtEnv` into the resulting `CV_TOKEN` (including stamped `Node *`).
5. **`compiler/src/ct/splice_seq.c`**:
   - Include `CV_TOKBUF` in `is_seq_kind()`.
   - When an element `CV_TOKEN` has `tok.node != NULL` and fits the target `CtSeqPos`, emit `tok.node` directly without re-lexing via `ct_lex_span`.

---

## 6. Alternatives Considered

1. **Functional `[]token` intrinsics (`meta.push_tok(seq: []token, t: token) -> []token`)**  
   - *Pros:* No new type needed.  
   - *Cons:* More verbose (`calls = meta.push_tok(calls, quote { ... });`) and O(n²) copying in loops unless backed by an internal persistent buffer.
2. **Built-in quote repetition syntax (`$(for x in xs { $pn.arg(&($x)); })`)**  
   - *Pros:* Compact for simple 1-to-1 mappings.  
   - *Cons:* Requires new parser/AST/quote-template grammar; awkward for conditional filtering, nested loops, or accumulating multiple token streams in a single pass. Can still be added later as sugar over `meta.Tokens`.
3. **Extending `meta.parse` with a caller-scope mode**  
   - *Rejected:* Breaks Craft's hygiene guarantee (Q152) by allowing arbitrary text strings to capture caller locals and bypass `unsafe` provenance.
