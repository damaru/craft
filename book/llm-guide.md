# Craft Quick Reference & Grammar (for LLMs and Coding Agents)

This page is a self-contained, high-density reference for reading and writing valid, idiomatic Craft. Every rule below is synchronized with `spec/language.md`, `spec/grammar.md`, and `spec/stdlib.md`.

---

## 1. Terse Overview of Craft

- **Compilation model:** Compiles to portable C99 (one `.craft` file = one unit emitting `.c` + `.crafti` interface). Zero hidden runtime, zero drop flags, zero implicit heap allocations.
- **Memory & ownership:** Affine ownership (`own(T)` via `box`/`box_zeroed`/`unbox`/`free`, `Drop` destructors) + non-lexical borrows (`&x` shared `ref(a, T)`, `^x` exclusive `mut(a, T)`) + static edge-inserted drops at control-flow joins. Optional `Arena` (`std/arena`), `Rc`/`Arc` (`std/rc`), and opt-in Boehm `gc(T)` (`--gc-binding`).
- **Types & arithmetic:** Fixed-width integers (`i8`..`i64`, `isize`, `u8`..`u64`, `usize`), IEEE-754 `f32`/`f64`, `bool`, `char` (Unicode scalar), `void`, `[N]T`, `[]T` (`slice`), `str(a)` (borrowed `{ ptr, len }`), tuples `(A, B)`, structs, tagged-union `enum`, untagged C `union`. All integer overflow wraps modulo 2^N (no signed-overflow UB); division by zero, bad shifts, and out-of-bounds index/slice trap. No implicit conversions (`as` required). Uninitialized `var x: T;` zero-initializes **only** when `Zeroable(T)`.
- **Functions, inference, closures:** Private `fn` and local bindings use Hindley-Milner inference; `pub` items, fields, `extern "C"`, and proofs require explicit types. Methods are qualified functions `fn Type.name(self: &Type, ...)`. Closures require explicit capture lists `use [&x, ^y]` and explicit storage (`&((A)->R)`, `^((A)->R)`, `own((A)->R)`, `gc((A)->R)`).
- **Generics & traits:** Parenthesized compile-time params `(T: type, a: lifetime, const N: usize)`, `where` bounds, `requirement` / `satisfy` (global coherence + orphan rule), sized two-pointer trait objects `dyn_ref(a, R)` / `dyn_mut(a, R)` / `dyn_own(R)`.
- **Errors:** No exceptions. Recoverable errors use `Result(T, E)` (sugar `T or E`) and `Option(T)` with `?`, `ErrFrom`, `e or fallback`, `e or else (err) { ... }`, and error-only `defer (e) { ... }`. Unrecoverable bugs `trap(msg)`.
- **Metaprogramming:** No C preprocessor. Compile-time `const`, `when (cond) { ... }`, `macro` / `comptime fn`, hygienic `quote { ... }` with `$splice`, reflection via `std/meta`, and derives via `std/derive`.
- **Contracts & proofs:** `requires(e)` / `ensures((r) => e)` / `old(x)`, `theorem name(...) -> P { ... }` (`by proof`, `by test(...)`, `by assume("...")`), core proof terms (`refl()`, `rewrite(h, p)`, `absurd(h)`, `todo()`), erased before C99 emission, independently checkable via `craft --judge`.
- **Concurrency:** Lexical structured concurrency: `scope [timeout(5s)] { ... }`, `start` (fail-fast) / `spawn` (independent), scoped stack borrows, `Send`/`Sync`, `select { ... }`, `Mutex`/`RwLock`/`Condvar`/`Channel` (`std/sync`), `Atomic` (`std/atomic`). No `async`/`await`.
- **Unsafe, FFI & dynamic:** Explicit `unsafe { ... }` for raw `ptr(T)`/`ptr const T`, `extern "C"` / `cinclude(header.h)`, `union` reads, `var` globals, `volatile_read`/`volatile_write`, `goto`, `std/setjmp`. Opt-in `Dyn` (`std/dyn`) and per-file `pragma(dynamic);`.

---

## 2. Critical Differences from C, Rust, Go, and C++

Avoid these common cross-language mistakes — every item below is a hard compile error in Craft:

| Do NOT write (C / Rust / Go / C++) | Write in Craft | Rule / Error |
|---|---|---|
| `let x = 1;` / `let mut x = 1;` | `const x = 1;` / `var x = 1;` | `let` is rejected (**E113**); `const` is immutable, `var` is mutable |
| `&mut x` / `&mut T` / `&mut [T]` | `^x` / `^T` (`mut(a, T)`) / `^[]T` (`slice_mut`) | Exclusive borrow operator and type sugar is `^`, not `&mut` |
| `struct Vec<T>` / `fn f<'a, T>(x: &'a T)` | `struct Vec(T: type)` / `fn f(a: lifetime, x: ref(a, T))` | No `<...>` angle brackets, no `'a` lifetimes; compile-time params go in `(...)` first |
| `impl Foo { fn bar(&self) {} }` | `fn Foo.bar(self: &Foo) -> T { ... }` | No `impl` blocks (**E113**); methods are qualified functions in the type's unit |
| `trait Eq { ... }` / `impl Eq for T` | `requirement Eq(T: type) { ... }` / `satisfy Eq(T) { ... }` | `trait`/`impl` are rejected (**E113**) |
| `#[derive(Eq, Hash)]` | `derive.derive_eq(T); derive.derive_hash(T);` | No attributes; call `std/derive` macros after the type declaration |
| `#include <stdio.h>` / `#define N 4` | `use io = include(std/io.craft);` / `const N: i32 = 4;` | Preprocessor directives are **E110** |
| `include("std/io.craft");` | `include(std/io.craft);` or `use io = include(std/io.craft);` | Stdlib imports are **bare** (no quotes, with `.craft`); project files use quotes `"foo.craft"` |
| `switch (x) { case 1: ... }` | `match x { 1 => { ... } default => { ... } }` | `switch` is **E109**; arms always use `{ ... }` blocks, no fall-through |
| `42u` / `100ULL` / `3.14f` | `42 as u32` / `100 as u64` / `3.14 as f32` | No numeric literal suffixes (**E101**), except duration `ms`/`s`/`m`/`h` |
| `a \| b & c` | `a \| (b & c)` | Mixing different bitwise ops without parens is **E108**; bitwise binds tighter than `==` |
| `0 <= x < 10` / `a or b or c` | `0 <= x && x < 10` / `(a or b) or c` | Comparisons and `or` are non-associative (**E106**) |
| `if (x = f())` / `a = b = 0;` | `x = f(); if x != 0 { ... }` | Assignment is a statement, never an expression (**E107**); conditions must be `bool` |
| `if p == Point { x: 0, y: 0 } {` | `if p == (Point { x: 0, y: 0 }) {` | Struct literals in `if`/`while`/`match` conditions require parens (**E105**) |
| `()` / `(x,)` / `var x: void;` | `void` (return only) / `x` / `ptr u8` | No 0- or 1-tuples (**E111**); `void` is return-only (**E319**) |
| `const x = 1; { const x = 2; }` | Use a distinct name (`x2`) | Shadowing an outer local/qualifier is **E201** |
| `const p: own(S) = ...; p.a = 1;` | `var p: own(S) = ...; p.a = 1;` | `const` is **deep**: mutating through `const own(T)` is **E003** |
| `const f = s.owned_field;` | `replace(^s.owned_field, new_v)` / `swap` / `take` | Partial moves out of structs/arrays/derefs are **E002** |
| `p.field` on `p: ptr S` | `unsafe { (*p).field }` | No auto-deref on raw `ptr(T)` (**E200**) |
| Go function-scoped `defer` | `defer { ... }` is **block-scoped** | Runs at enclosing `{ ... }` exit (each loop iteration!), LIFO with drops |
| `fn @foo(...)` / `law f(...) by proof;` | `macro foo(...)` or `comptime fn foo(...)` / `theorem f(...) { ... }` | `fn @` and `law` are deprecated aliases; write `macro`/`comptime fn` and `theorem` |
| `select { r = ch.recv() => { ... } }` | Add `cancelled => { ... }` arm | Blocking `select` without `cancelled` is **E316** |
| `r.field` on `Rc(T)` / `Arc(T)` | `r.get().field` | `Rc`/`Arc` do not satisfy `Deref`; `Deref` types declare no `self` methods (**E321**) |
| `io.IoErr`, `sync.Atomic`, `error.ErrObj` | `rw.IoErr` (`std/rw`), `atomic.Atomic` (`std/atomic`), `errobj.ErrObj` (`std/errobj`) | Check exact module homes (Appendix B); `Task`/`Cancelled`/`sleep`/`checkpoint` are prelude |

---

## 3. Canonical Idioms at a Glance

```craft
// 1. Imports, structs, methods, derives
use io = include(std/io.craft);
use derive = include(std/derive.craft);

pub struct Point { pub x: i32, pub y: i32 }
derive.derive_eq(Point);

pub fn Point.shift(self: ^Point, dx: i32, dy: i32) -> void {
    self.x += dx;
    self.y += dy;
}

// 2. Generics, requirement, satisfy, trait object
pub requirement Area(T: type) {
    fn area(self: ref(T)) -> f64;
}
fn box_area(a: lifetime, s: dyn_ref(a, Area)) -> f64 { return s.area(); }

// 3. Errors: T or E, ?, or, or else (block!), defer (e)
fn load(path: str) -> usize or rw.IoErr {
    const raw = io.read_file(path)?;
    defer (e) { io.eprintln("failed"); }
    const n = parse_len(raw[..]) or else (err) { return Err(err); };
    return Ok(n);
}

// 4. Closures (explicit capture list)
var sum: i32 = 0;
const add = (x: i32) use [^sum] -> void => { sum += x; };

// 5. Structured concurrency
scope timeout(5s) {
    const t = start compute(data[..]);
    const res = t.join() or 0;
}

// 6. Hygienic macro
macro check(cond: expr) -> stmt {
    return quote { if !($cond) { trap("check failed"); } };
}

// 7. Contract + theorem
fn inc(n: u32) -> u32 requires(n < 100) ensures((r) => r == n + 1) by test(all()) {
    return n + 1;
}
theorem flip2(b: bool) -> eq(bool, !(!b), b) {
    match b { true => { return refl(); } false => { return refl(); } }
}
```

---

## 4. Concise Complete Grammar (EBNF)

Notation: `=` defines, `|` choice, `[ x ]` optional, `{ x }` zero or more, `x_list(sep)` = `x { sep x } [ sep ]`. Normative source: `spec/grammar.md`.

### 4.1 Lexical Tokens & Keywords

```ebnf
ident            = ( "a".."z" | "A".."Z" | "_" ) { "a".."z" | "A".."Z" | "0".."9" | "_" } ;
splice           = "$" ident ;                             (* inside quote { ... } only *)
int_literal      = dec_int | "0x" hex_digits | "0o" oct_digits | "0b" bin_digits ;
float_literal    = dec_int "." dec_int [ exp ] | dec_int exp ;
duration_literal = dec_int ( "ms" | "s" | "m" | "h" ) ;    (* u64 milliseconds *)
char_literal     = "'" ( char | escape | "\u{" hex_digits "}" ) "'" ;
string_literal   = '"' { char | escape } '"' | "r" { "#" } '"' { any_byte } '"' { "#" } ;
```

- **Reserved words:** `alignof as asm break const continue default defer else enum extern false fn for goto if in match null or pub quote return scope sizeof spawn start static struct switch test true type union unsafe use var when while`
- **Contextual words:** `requirement satisfy theorem law requires ensures by old decreases where timeout pragma lifetime comptime macro exists forall select diverges typeof` (plus `list`, `map` in `pragma(dynamic);` files)
- **Comments:** `// ...` and non-nesting `/* ... */`.

### 4.2 Files, Items, and Declarations

```ebnf
file             = [ file_pragma ] { item } ;
file_pragma      = "pragma" "(" pragma_name [ "(" const_expr_list ")" ] ")" ";" ;
item_pragma      = "pragma" "(" pragma_name [ "(" const_expr_list ")" ] ")" ;
pragma_name      = "dynamic" | "comptime_type_args" | "packed" | "align" | "non_exhaustive" | "no_copy" | ident ;

item             = { item_pragma }
                   ( import | const_item | var_item
                   | struct_decl | enum_decl | union_decl | type_alias
                   | fn_decl | method_decl | macro_decl | extern_block | export_fn
                   | requirement_decl | satisfy_decl | theorem_decl | law_decl
                   | test_item | when_form | postfix_level ";" ) ;

import           = [ "use" ident "=" ] ( "include" | "cinclude" ) "(" import_path ")" ";" ;
import_path      = string_literal | bare_path | expr ;
bare_path        = ident { ( "/" | "." | "-" ) ident } ;

vis              = [ "pub" ] ;
const_item       = vis "const" ident [ ":" type ] [ "=" expr ] ";" ;
var_item         = vis "var" ident ":" type [ "=" expr ] ";" ;

struct_decl      = vis "struct" ident [ generic_params ] [ where_clause ] ( "{" [ field_list ] "}" | ";" ) ;
field            = vis ident ":" type ;
enum_decl        = vis "enum" ident [ generic_params ] [ ":" type ] [ where_clause ] "{" [ variant_list ] "}" ;
variant          = ident [ "(" type_list ")" ] [ "=" const_expr ] ;
union_decl       = vis "union" ident [ generic_params ] [ where_clause ] "{" [ field_list ] "}" ;
type_alias       = vis "type" ident [ generic_params ] "=" type ";" ;

generic_params   = "(" generic_param { "," generic_param } [ "," ] ")" ;
generic_param    = ident ":" "type"
                 | ident ":" "lifetime" { "+" ident }
                 | "const" ident ":" type ;
where_clause     = "where" constraint { "," constraint } ;
constraint       = path "(" type_list ")" | ident ":" path ;

fn_decl          = vis [ "unsafe" ] "fn" ident fn_sig ( block | ";" )
                 | vis "comptime" "fn" ident fn_sig ( block | ";" ) ;
method_decl      = vis [ "unsafe" ] "fn" ident [ generic_params ] "." ident fn_sig block ;
macro_decl       = vis "macro" ident "(" [ param_list ] ")" "->" type block ;
fn_sig           = "(" [ param_list ] ")" [ "->" type | "diverges" ] [ where_clause ] { contract } ;
param            = [ "var" ] ident [ ":" type ] | ident ":" "..." type | generic_param ;
contract         = "requires" "(" expr ")" | "ensures" "(" closure ")" | "by" discharge ;

extern_block     = "extern" "\"C\"" "{" { "fn" ident fn_sig ";" | "type" ident ";" } "}" ;
export_fn        = "pub" "extern" "\"C\"" "fn" ident fn_sig block ;

requirement_decl = vis "requirement" ident generic_params [ where_clause ] "{" { req_member } "}" ;
req_member       = "fn" ident fn_sig ";" | "theorem" ident "(" [ param_list ] ")" "->" expr ";" ;
satisfy_decl     = [ "unsafe" ] "satisfy" [ generic_params ] path "(" type_list ")" [ where_clause ] "{" { sat_member } "}" ;
sat_member       = "const" ident "=" expr ";"
                 | "theorem" ident "by" discharge ";"
                 | ( "requires" | "ensures" ) "by" discharge ";" ;

theorem_decl     = vis "theorem" ident "(" [ param_list ] ")" "->" expr [ "by" discharge ] ( ";" | block ) ;
law_decl         = vis "law" ident "(" [ param_list ] ")" "->" expr "by" discharge ";" ;  (* deprecated alias *)
discharge        = "proof" [ "(" ident ")" ] | "test" "(" test_domain ")" | "assume" "(" string_literal ")" | "check" "(" ident ")" ;
test_domain      = "all" "(" ")" | expr ( ".." | "..=" ) expr | "sample" "(" expr ")" ;
test_item        = "test" string_literal block ;
```

### 4.3 Types

```ebnf
type             = fn_type | result_type ;
fn_type          = "(" [ type_list ] ")" "->" type ;               (* right-associative *)
result_type      = prefix_type [ "or" prefix_type ] ;              (* T or E = Result(T, E), non-assoc *)
prefix_type      = ( "const" | "&" | "^" | "own" | "ptr" | "gc" | "ref" | "mut" ) prefix_type | type_term ;
type_term        = "typeof" "(" expr ")"
                 | path [ "(" type_arg_list ")" ]
                 | "[" const_expr "]" type                         (* array [N]T *)
                 | "[" "]" type                                    (* slice []T; ^[]T via prefix ^ *)
                 | "(" type ")"
                 | "(" type "," type { "," type } [ "," ] ")"      (* tuple >= 2 elems *)
                 | "_" | splice ;
type_arg         = type | lifetime | const_expr | dyn_bound ;
lifetime         = ident | "static" | "_" ;
dyn_bound        = path { "+" ( path | "static" ) } ;              (* dyn_own(R + Send + a) *)
path             = ident { "." ident } ;
```

### 4.4 Statements, Control Flow, and Patterns

```ebnf
block            = "{" { stmt } [ expr ] "}" ;
stmt             = ";" | let_stmt | assign_stmt | expr ";" | block_stmt
                 | "return" [ expr ] ";" | "break" [ ident ] ";" | "continue" [ ident ] ";"
                 | "defer" [ "(" ident ")" ] block | "goto" ident ";" | ident ":" stmt
                 | "asm" "(" string_literal { "," expr } ")" ";" | when_form | item ;

let_stmt         = ( "const" | "var" ) binder [ ":" type ] [ "=" expr ] ";" ;
binder           = ident | "_" | "(" binder "," binder { "," binder } [ "," ] ")" ;
assign_stmt      = expr ( "=" | "+=" | "-=" | "*=" | "/=" | "%=" | "&=" | "|=" | "^=" | "<<=" | ">>=" ) expr ";" ;
block_stmt       = if_expr | match_expr | while_stmt | for_stmt | "unsafe" block | scope_block | block ;
scope_block      = "scope" [ "timeout" "(" expr ")" ] block ;

if_expr          = "if" cond_expr block [ "else" ( if_expr | block ) ] ;
match_expr       = "match" cond_expr "{" { ( "default" | pattern [ "if" expr ] ) "=>" block } "}" ;
while_stmt       = "while" cond_expr [ "decreases" "(" expr ")" ] block ;
for_stmt         = "for" ident "in" ( range | cond_expr ) [ "decreases" "(" expr ")" ] block
                 | "for" "(" [ for_init ] ";" [ expr ] ";" [ for_step ] ")" [ "decreases" "(" expr ")" ] block ;

pattern          = single_pat { "|" single_pat } ;
single_pat       = "_" | "true" | "false" | string_literal | ident
                 | [ "-" ] int_literal [ "..=" [ "-" ] int_literal ]
                 | char_literal [ "..=" char_literal ]
                 | path [ "(" pattern_list ")" ]
                 | path "{" [ field_pat_list ] "}"                 (* supports trailing ".." *)
                 | "(" pattern "," pattern { "," pattern } [ "," ] ")" ;
```

### 4.5 Expressions (Precedence 11 Loosest → 1 Tightest)

```ebnf
expr             = lor_level [ "or" ( lor_level | "else" [ "(" pattern ")" ] block ) ] ;  (* 11, non-assoc *)
lor_level        = land_level { "||" land_level } ;                                       (* 10 *)
land_level       = cmp_level { "&&" cmp_level } ;                                         (* 9 *)
cmp_level        = bit_level [ ( "==" | "!=" | "<" | "<=" | ">" | ">=" ) bit_level ] ;    (* 8, non-assoc *)
bit_level        = shift_level { "&" shift_level }                                        (* 7, no mixing *)
                 | shift_level { "^" shift_level }
                 | shift_level { "|" shift_level } ;
shift_level      = add_level { ( "<<" | ">>" ) add_level } ;                              (* 6 *)
add_level        = mul_level { ( "+" | "-" ) mul_level } ;                                (* 5 *)
mul_level        = cast_level { ( "*" | "/" | "%" ) cast_level } ;                        (* 4 *)
cast_level       = prefix_level { "as" type } ;                                           (* 3 *)
prefix_level     = ( "-" | "!" | "~" | "&" | "^" | "*" ) prefix_level | postfix_level ;   (* 2 *)
postfix_level    = primary { "(" [ arg_list ] ")" | "[" ( expr | range ) "]"
                           | "." ident | "." int_literal | "{" [ field_init_list ] "}" | "?" } ; (* 1 *)

range            = [ lor_level ] ( ".." | "..=" ) [ lor_level ] ;
primary          = literal | path | "(" expr ")" | "(" expr "," expr { "," expr } [ "," ] ")"
                 | "[" [ ".." | expr { "," expr } [ "," [ ".." ] ] ] "]"                  (* array literal *)
                 | closure | if_expr | match_expr | block | "unsafe" block | scope_block
                 | "start" expr | "spawn" expr | select_expr | when_form | quote_form | splice
                 | ( "forall" | "exists" ) "(" ident ":" type "," expr ")"
                 | ( "sizeof" | "alignof" ) "(" type ")"
                 | "list" "[" [ expr_list ] "]" | "map" "{" [ map_entry_list ] "}" ;      (* dynamic files *)

closure          = "(" [ closure_params ] ")" [ "use" "[" [ capture_list ] "]" ] [ "->" type ] "=>" ( block | expr ) ;
capture          = [ "&" | "^" ] ident ;
select_expr      = "select" "{" { [ pattern "=" ] ( postfix_level | "timeout" "(" expr ")" | "cancelled" | "default" ) "=>" block } "}" ;
when_form        = "when" "(" const_expr ")" block [ "else" ( when_form | block ) ] ;
quote_form       = "quote" "{" token_tree "}" ;
```

### 4.6 Key Disambiguation Rules

1. **Condition position (`cond_expr`):** top-level struct literals `T { ... }` are disabled so `{` unambiguously opens the body block; parenthesize `(T { ... })`.
2. **Range borrows:** `a[lo..hi]` is a postfix shared slice; `^a[lo..hi]` borrows `a` mutably as `slice_mut` (never a temporary).
3. **Closure vs tuple vs grouping:** `(...)` followed by `use`, `->`, or `=>` is a closure; otherwise 2+ comma-separated items is a tuple and 1 item is grouping.
4. **Neutral call arguments:** `arg_list` accepts both expressions and types; the callee's parameter kinds (`T: type` vs value) resolve each argument.
5. **Prefix vs binary `&`, `^`, `*`:** prefix `&`/`^` borrow (or form `&T`/`^T` types), prefix `*` dereferences; binary `&`/`^` are bitwise, binary `*` multiplies.

---
[Index](index.md) | [Chapter 1. A Tutorial Introduction →](ch01-introduction.md) | [Appendix C. Error Reference](appendix-c-error-reference.md)
