# SafeC Grammar

Date: 2026-12-04. Status: **normative**. This document gives the complete syntax of SafeC. It replaces the `cat.sc` subset that was Annex C of `spec/language.md` (Q114). The meaning of every form, and every rule that is not purely syntactic (types, kinds, borrows, placement of pragmas, `unsafe`-only forms), is in `spec/language.md` and the documents it cites; where this grammar accepts a form that a semantic rule rejects, the semantic rule applies and the program is an error.

Notation: EBNF. `=` defines, `|` separates alternatives, `[ x ]` is optional, `{ x }` is zero or more, `( ... )` groups. Terminals are quoted. `x_list(sep)` abbreviates `x { sep x } [ sep ]` (a separated list that may end with the separator). Comments in the grammar start with `(*` and end with `*)`.

---

## 1. Lexical grammar

The lexer reads UTF-8 source (language.md §1.1) and produces the tokens below, always taking the longest match. Whitespace and comments separate tokens and are otherwise discarded.

```
whitespace     = " " | "\t" | "\r" | "\n" ;
line_comment   = "//" { any char except "\n" } ;
block_comment  = "/*" { any char } "*/" ;          (* does not nest, §1.2 *)

ident          = ident_start { ident_char } ;      (* not a reserved word *)
ident_start    = "a".."z" | "A".."Z" | "_" ;
ident_char     = ident_start | "0".."9" ;

splice         = "$" ident ;                       (* no space; only inside a token_tree of a quote_form, §1.5, Q113; in a list position a splice of a []token stands for zero or more elements, §3.5, Q152 *)

int_literal    = dec_int | hex_int | oct_int | bin_int ;
dec_int        = digit { digit | "_" } ;           (* "010" is decimal ten, §5 *)
hex_int        = "0x" hex_digit { hex_digit | "_" } ;
oct_int        = "0o" oct_digit { oct_digit | "_" } ;
bin_int        = "0b" bin_digit { bin_digit | "_" } ;
float_literal  = dec_int "." dec_int [ exponent ] | dec_int exponent ;
exponent       = ( "e" | "E" ) [ "+" | "-" ] dec_int ;
duration_literal = dec_int duration_suffix ;     (* decimal only, last char before the suffix is a digit, no space, §5, Q112 *)
duration_suffix = "ms" | "s" | "m" | "h" ;
char_literal   = "'" ( char_char | escape | "\u{" hex_digit { hex_digit } "}" ) "'" ;
string_literal = '"' { string_char | escape } '"' | raw_string ;
raw_string     = "r" '"' { any byte } '"'
               | "r" "#"{n} '"' { any byte } '"' "#"{n} ;   (* n >= 1; verbatim body, §5, Q141 *)
escape         = "\n" | "\t" | "\r" | "\0" | "\\" | '\"' | "\'" | "\x" hex_digit hex_digit ;
```

Lexical rules:
- A numeric literal must not be followed directly by an identifier character, except for a duration suffix on a decimal integer and the exponent of a float (`10u8`, `5sec`, `0x10s` and `1.5s` are errors, §5).
- A raw string starts where the letter `r` is immediately followed by `"` or `#`; otherwise `r` begins an `ident`. A raw string takes its body as the source bytes verbatim (no escapes, line ends normalised to `\n`) up to the first `"` followed by the same number `n` of `#` as opened it (for `r"` the first `"`); one that is not closed before the end of the file is E115 (§5, Q141).
- `@` is reserved for the deprecated alias `fn @name` of a compile-time function, accepted during the migration window only (§2.3, language.md §1.5); `$` only as part of `splice`.
- The reserved words of language.md §1.4 are tokens of their own and never `ident`: `alignof as asm break const continue default defer else enum extern false fn for goto if in match null or pub quote return scope sizeof spawn start static struct switch test true type union unsafe use var when while`.
- Contextual words are `ident` tokens that the syntactic grammar names in specific positions (shown in the grammar as quoted words with a `(* ctx *)` note): `requirement satisfy law theorem requires ensures by old decreases where timeout pragma lifetime`, `comptime` immediately before `fn` in a function declaration (after an optional `vis`), `macro` at the head of a declaration, `exists` and `forall` when immediately followed by `(` (the quantifier, §2.9, Q151), the pragma names, and, in a dynamic file only, `list` and `map`, which are reserved there (§1.4, Q101).
- The `_` token alone is the hole/wildcard; `_x` is an ordinary identifier.
- Punctuators: `( ) [ ] { } , ; : . .. ..= -> => ? @ $` and the operators of §2.8.

---

## 2. Syntactic grammar

### 2.1 Files and items

```
file           = [ file_pragma ] { item } ;
file_pragma    = "pragma" "(" pragma_name [ "(" const_expr_list ")" ] ")" ";" ;
                                                   (* must be the first item, §3.1, Q111 *)
item_pragma    = "pragma" "(" pragma_name [ "(" const_expr_list ")" ] ")" ;   (* no ";" *)
pragma_name    = ident ;                           (* dynamic | comptime_type_args | packed | align | non_exhaustive | no_copy | may_dangle *)

item           = { item_pragma } item_body ;
item_body      = import
               | const_item | var_item
               | struct_decl | enum_decl | union_decl | type_alias
               | fn_decl | method_decl | extern_block | export_fn
               | macro_decl
               | requirement_decl | satisfy_decl | theorem_decl | law_decl
               | test_item
               | when_form                         (* item-level conditional, §3.4 *)
               | postfix_level ";" ;               (* a call to a comptime fn that yields one or more items, §3.5, Q152 *)

import         = ( "include" | "cinclude" ) "(" import_path ")" ";"
               | "use" ident "=" ( "include" | "cinclude" ) "(" import_path ")" ";" ;
import_path    = string_literal | bare_path | expr ;   (* a computed str is allowed, §3.3 *)
bare_path      = ident { ( "/" | "." | "-" ) ident } ;

vis            = [ "pub" ] ;
const_item     = vis "const" ident [ ":" type ] [ "=" expr ] ";" ;
                                                   (* the initializer may be omitted only in a compiler-provided unit,
                                                      where "pub const NAME: T;" (type required) is an intrinsic constant
                                                      whose value the compiler supplies (std/target); E116 elsewhere,
                                                      language.md §3.1, Q147 *)
var_item       = vis "var" ident ":" type [ "=" expr ] ";" ;
```

### 2.2 Type declarations

```
struct_decl    = vis "struct" ident [ generic_params ] [ where_clause ] ( "{" [ field_list ] "}" | ";" ) ;
                                                   (* where on a type declaration: requirement constraints only, generics.md §1, Q156;
                                                      ";" in place of the braces is an intrinsic type declaration, legal only in a
                                                      compiler-provided unit (E116 elsewhere), language.md §3.1, Q147, Q157;
                                                      "struct S {}" stays the unit struct *)
field_list     = field { "," field } [ "," ] ;
field          = vis ident ":" type ;

enum_decl      = vis "enum" ident [ generic_params ] [ ":" type ] [ where_clause ] "{" [ variant_list ] "}" ;
                                                             (* ": T" is the underlying integer type, language.md §4.3b, Q200 *)
variant_list   = variant { "," variant } [ "," ] ;
variant        = ident [ "(" type { "," type } [ "," ] ")" ] [ "=" const_expr ] ;  (* discriminant, Q200 *)

union_decl     = vis "union" ident [ generic_params ] [ where_clause ] "{" [ field_list ] "}" ;
type_alias     = vis "type" ident [ generic_params ] "=" type ";" ;

generic_params = "(" generic_param { "," generic_param } [ "," ] ")" ;
generic_param  = ident ":" "type"
               | ident ":" "lifetime" { "+" ident }       (* "lifetime" ctx; b: lifetime + a, §10.6 *)
               | "const" ident ":" type ;
where_clause   = "where" constraint { "," constraint } ;  (* "where" ctx *)
constraint     = path "(" type_list ")"
               | ident ":" path ;                         (* T: R is sugar for R(T), §9.8 *)
```

### 2.3 Functions, methods and foreign code

```
fn_decl        = vis [ "unsafe" ] "fn" ident fn_sig ( block | ";" ) ;
               | vis "comptime" "fn" ident fn_sig ( block | ";" ) ;
                                                   (* ";" for a foreign declaration, §13.3, or an intrinsic
                                                      declaration in a compiler-provided unit (E116 elsewhere), §3.1, Q147.
                                                      With "comptime" the signature is restricted: no "unsafe", no
                                                      where clause and no contract clauses (E114); a second
                                                      "comptime" is a syntax error; "unsafe comptime fn" is
                                                      unavailable.  "fn @name ..." is the deprecated alias of
                                                      "comptime fn name ...", accepted during migration. *)
method_decl    = vis [ "unsafe" ] "fn" type_head "." ident fn_sig block ;
type_head      = ident [ "(" generic_param { "," generic_param } ")" ] ;
                                                   (* fn List(T: type).push_front(...), generics.md §1 *)
fn_sig         = "(" [ param_list ] ")" [ result ] [ where_clause ] { contract } ;
result         = "->" type
               | "diverges" ;                      (* "diverges" ctx; only in an fn declaration, never returns, §6.3, Q149 *)
param_list     = param { "," param } [ "," [ "..." ] ] | "..." ;
                                                   (* "..." only in a foreign declaration, §13.3 *)
param          = [ "var" ] ident [ ":" type ]      (* type omitted only in private fns, §6.1 *)
               | ident ":" "..." type              (* rest parameter: last parameter of a comptime fn only, type is token or a refinement, E117, Q167 *)
               | generic_param ;                    (* compile-time params come first, §9.8 *)
contract       = "requires" "(" expr ")"
               | "ensures" "(" closure ")"
               | "by" discharge ;                   (* ctx words, §9.9 *)

extern_block   = "extern" string_literal "{" { extern_member } "}" ;   (* string is "C" *)
extern_member  = "fn" ident fn_sig ";"
               | "type" ident ";" ;                 (* opaque foreign type, §13.3, Q74 *)
export_fn      = "pub" "extern" string_literal "fn" ident fn_sig block ;   (* §6.8 *)

macro_decl     = vis "macro" ident "(" [ param_list ] ")" "->" type block ;
                                                   (* sugar for the canonical form with the same signature, §3.1;
                                                      a checked synonym: "-> prop" is E112 and names "theorem";
                                                      it must have a body, since a bodiless declaration is an
                                                      intrinsic and intrinsics are written "comptime fn ...;" in a
                                                      compiler-provided unit (E116 elsewhere) *)
```

### 2.4 Requirements, satisfactions, theorems and tests

```
requirement_decl = vis "requirement" ident req_generics [ where_clause ]
                   "{" { req_member } "}" ;
req_generics   = "(" [ req_generic_param { "," req_generic_param } [ "," ] ] ")" ;
req_generic_param = [ "out" ] ident ":" "type"     (* "out" is a contextual word here only: an output
                                                      parameter, rules.md H.2.  Outputs trail the inputs,
                                                      and at least one input comes before them. *)
               | ident ":" "lifetime" { "+" ident }
               | "const" ident ":" type ;
req_member     = "fn" ident fn_sig ";"
               | "theorem" ident "(" [ param_list ] ")" "->" prop_expr ";" ;

satisfy_decl   = [ "unsafe" ] "satisfy" [ generic_params ] path "(" type_list ")"
                 [ where_clause ] "{" { sat_member } "}" ;
                                                   (* "unsafe" only for Send/Sync, Q57; generic form, Q97 *)
sat_member     = "const" ident "=" expr ";"
               | "theorem" ident "by" discharge ";"
               | ( "requires" | "ensures" ) "by" discharge ";" ;

theorem_decl   = vis "theorem" ident "(" [ param_list ] ")" "->" prop_expr
                 [ "by" discharge ] ( ";" | block ) ;
                                                   (* a body implies "by proof"; a body with any other mode is
                                                      E515; no body and no mode is an open theorem (the report
                                                      says open, and it fails the gate), §9.9, rules.md B.2 *)
law_decl       = vis "law" ident "(" [ param_list ] ")" "->" prop_expr "by" discharge ";" ;
                                                   (* deprecated alias of theorem_decl during migration;
                                                      the requirement and satisfaction lines accept "law" too *)
discharge      = "proof" [ "(" ident ")" ]
               | "test" "(" test_domain ")"
               | "assume" "(" string_literal ")"
               | "check" "(" ident ")" ;
test_domain    = "all" "(" ")" | expr range_op expr | "sample" "(" expr ")" ;
prop_expr      = expr ;                             (* a compile-time expression of type prop, rules.md B.1 *)

test_item      = "test" expr block ;                (* at item start, §1.4; also accepted in statement position.
                                                      E212 (name not a string literal) and E213 (not at
                                                      item level) are checks after parsing, Q195 *)
```

### 2.4 Requirements, satisfactions, laws and tests

```
requirement_decl = vis "requirement" ident req_generics [ where_clause ]
                   "{" { req_member } "}" ;
                                                   (* req_generics: §2.4 above; `out` contextual in a requirement's
                                                      parameter list only, rules.md H.2 *)
req_member     = "fn" ident fn_sig ";"
               | "law" ident "(" [ param_list ] ")" "->" prop_expr ";" ;

satisfy_decl   = [ "unsafe" ] "satisfy" [ generic_params ] path "(" type_list ")"
                 [ where_clause ] "{" { sat_member } "}" ;
                                                   (* "unsafe" only for Send/Sync, Q57; generic form, Q97 *)
sat_member     = "const" ident "=" expr ";"
               | "law" ident "by" discharge ";"
               | ( "requires" | "ensures" ) "by" discharge ";" ;

law_decl       = vis "law" ident "(" [ param_list ] ")" "->" prop_expr "by" discharge ";" ;
discharge      = "proof" [ "(" ident ")" ]
               | "test" "(" test_domain ")"
               | "assume" "(" string_literal ")"
               | "check" "(" ident ")" ;
test_domain    = "all" "(" ")" | expr range_op expr | "sample" "(" expr ")" ;
prop_expr      = expr ;                             (* a compile-time expression of type prop, rules.md B.1 *)

test_item      = "test" expr block ;                (* at item start, §1.4; also accepted in statement position.
                                                      E212 (name not a string literal) and E213 (not at
                                                      item level) are checks after parsing, Q195 *)
```

### 2.5 Types

```
type           = fn_type | result_type ;
fn_type        = "(" [ type_list ] ")" "->" type ;          (* right-associative, §4.6 *)
result_type    = prefix_type [ "or" prefix_type ] ;         (* T or E, non-associative, errors.md §2.1 *)
prefix_type    = prefix_op prefix_type | type_term ;
prefix_op      = "const" | "&" | "^" | ident ;              (* own, ptr, gc, ref, mut written as a prefix, §4.2 *)
type_term      = "typeof" "(" expr ")"                     (* contextual: "typeof" immediately before "(", language.md §4.2, Q199 *)
               | path [ "(" type_arg_list ")" ]             (* constructor call or generic type; vec(T, N), mask(N), Q202 *)
               | "[" const_expr "]" type                    (* array [N]T *)
               | "[" "]" type                               (* slice []T; ^[]T via prefix "^" *)
               | "(" type ")"                               (* grouping *)
               | "(" type "," type { "," type } [ "," ] ")" (* tuple, two or more elements, §4.3d *)
               | "_"                                        (* type hole, §6.1, Q100 *)
               | splice ;                                   (* inside a quote_form only *)
type_arg_list  = type_arg { "," type_arg } [ "," ] ;
type_arg       = type | lifetime | const_expr | dyn_bound ;
lifetime       = ident | "static" | "_" ;                   (* "_" elides the lifetime *)
dyn_bound      = path { "+" ( path | "static" ) } ;          (* dyn_own(R + Send), dyn_own(R + a), Q57, Q135; a bound naming a lifetime is a lifetime bound *)
type_list      = type { "," type } [ "," ] ;
path           = ident { "." ident } ;                      (* module-qualified name, §2.1 *)
```

A prefix word is `const` (allowed only as a raw-pointer pointee, language.md §4.2, Q120) or one of the single-argument builtin constructors (`own`, `ptr`, `gc`, and `ref`/`mut` without a lifetime) and binds to the single type term that follows (§4.2). Whether a `type_arg` is a type, a lifetime or a constant is fixed by the constructor's parameters, as for call arguments (§2.9, Q109).

### 2.6 Statements and blocks

```
block          = "{" { stmt } [ tail_expr ] "}" ;
tail_expr      = expr ;                             (* no ";", §8.2 *)

stmt           = ";"
               | let_stmt
               | assign_stmt
               | expr_stmt
               | block_stmt
               | return_stmt | break_stmt | continue_stmt
               | defer_stmt
               | goto_stmt | label_stmt
               | asm_stmt
               | when_form
               | item ;                              (* local const and named items only where language.md allows them *)

let_stmt       = ( "const" | "var" ) binder [ ":" type ] [ "=" expr ] ";" ;
binder         = ident | "_" | "(" binder "," binder { "," binder } [ "," ] ")"
               | struct_pattern ;                  (* tuple and struct destructuring, §6.1, Q31, Q108; a struct pattern here must be irrefutable, E300 *)
                                                   (* field-pattern syntax is the struct_pattern of §2.7 *)
assign_stmt    = place assign_op expr ";" ;
assign_op      = "=" | "+=" | "-=" | "*=" | "/=" | "%=" | "&=" | "|=" | "^=" | "<<=" | ">>=" ;
place          = expr ;                             (* must denote a place, §7.2 *)
expr_stmt      = expr ";" ;
block_stmt     = if_expr | match_expr | loop_stmt | unsafe_block | scope_block | block ;
                                                   (* block-bodied forms need no ";", §1.3 *)

return_stmt    = "return" [ expr ] ";" ;
break_stmt     = "break" [ ident ] ";" ;
continue_stmt  = "continue" [ ident ] ";" ;
defer_stmt     = "defer" [ "(" ident ")" ] block ;  (* control-flow.md §1 *)
goto_stmt      = "goto" ident ";" ;                 (* inside unsafe only, §8.6 *)
label_stmt     = ident ":" stmt ;                   (* goto target or loop label *)
asm_stmt       = "asm" "(" string_literal { "," expr } ")" ";" ;   (* unsafe only, target extension, §1.4 *)
unsafe_block   = "unsafe" block ;
scope_block    = "scope" [ "timeout" "(" expr ")" ] block ;      (* concurrency.md §2 *)
```

### 2.7 Control flow

```
if_expr        = "if" cond_expr block [ "else" ( if_expr | block ) ] ;
match_expr     = "match" cond_expr "{" { arm } "}" ;
arm            = arm_head "=>" ( block | expr "," ) ;
arm_head       = "default"                           (* catch-all arm; only as the last arm, no guard, Q121 *)
               | pattern [ "if" expr ] ;
                                                   (* expression arms only in errors.md desugaring; user arms use blocks, §8.4 *)

loop_stmt      = while_stmt | for_stmt ;
while_stmt     = "while" cond_expr [ decreases ] block ;
for_stmt       = "for" ident "in" ( range | cond_expr ) [ decreases ] block
               | "for" "(" [ for_init ] ";" [ expr ] ";" [ for_step ] ")" [ decreases ] block ;
for_init       = ( "const" | "var" ) binder [ ":" type ] "=" expr | place assign_op expr ;
for_step       = place assign_op expr ;
decreases      = "decreases" "(" expr ")" ;          (* "decreases" ctx *)

cond_expr      = expr_nostruct ;                     (* condition position, §8.3, Q103 *)
```

A loop may be labelled by a `label_stmt` written directly before it (`outer: while ...`).

**Patterns.**

```
pattern        = or_pattern ;
or_pattern     = single_pattern { "|" single_pattern } ;
single_pattern = "_"                                  (* wildcard, allowed at any depth; a top-level unguarded "_" arm is a catch-all like "default", Q121 *)
               | [ "-" ] int_literal [ "..=" [ "-" ] int_literal ]
               | char_literal [ "..=" char_literal ]
               | "true" | "false"
               | string_literal                       (* only where language.md allows it *)
               | ident                                (* binding, or a unit variant / constant *)
               | path [ "(" pattern_list ")" ]        (* enum variant, Shape.Circle(r), Some(x) *)
               | struct_pattern                       (* struct destructuring, §4.3a; also a binder, §2.6 *)
                                                      (* outside the declaring unit: names pub fields only, ".." skips private ones, §6.6, E204 *)
               | "(" pattern "," pattern { "," pattern } [ "," ] ")" ;   (* tuple pattern *)
pattern_list   = pattern { "," pattern } [ "," ] ;
field_pattern_list = field_pattern { "," field_pattern } [ "," ] [ ".." ] | ".." ;
field_pattern  = ident [ ":" pattern ] ;
struct_pattern = path "{" [ field_pattern_list ] "}" ;   (* struct destructuring of §4.3a *)
```

### 2.8 Expressions

The levels follow the table of language.md §7.1 (Q104), from loosest to tightest. Each level names the level below it.

```
expr           = or_level ;

or_level       = lor_level [ "or" ( lor_level | or_handler ) ] ;  (* level 11, non-associative *)
or_handler     = "else" [ "(" pattern ")" ] block ;               (* errors.md §2.3, Q126; not a closure *)
lor_level      = land_level { "||" land_level } ;                 (* level 10 *)
land_level     = cmp_level { "&&" cmp_level } ;                   (* level 9 *)
cmp_level      = bit_level [ cmp_op bit_level ] ;                 (* level 8, non-associative *)
cmp_op         = "==" | "!=" | "<" | "<=" | ">" | ">=" ;
bit_level      = and_chain | xor_chain | or_chain ;               (* level 7, one operator per chain, Q105 *)
and_chain      = shift_level { "&" shift_level } ;
xor_chain      = shift_level { "^" shift_level } ;
or_chain       = shift_level { "|" shift_level } ;
shift_level    = add_level { ( "<<" | ">>" ) add_level } ;        (* level 6 *)
add_level      = mul_level { ( "+" | "-" ) mul_level } ;          (* level 5 *)
mul_level      = cast_level { ( "*" | "/" | "%" ) cast_level } ;   (* level 4 *)
cast_level     = prefix_level { "as" type } ;                      (* level 3, Q134 *)
prefix_level   = ( "-" | "!" | "~" | "&" | "^" | "*" ) prefix_level
               | postfix_level ;                                   (* level 2, Q134 *)
postfix_level  = primary { postfix_op } ;                          (* level 1 *)
postfix_op     = "(" [ arg_list ] ")"            (* call *)
               | "!" ( "(" { token } ")" | "{" { token } "}" | "[" { token } "]" )  (* token-tree macro call sugar: desugars to callee(quote { ... }) with balanced delimiters and $ splices, ISS-659 *)
               | "[" expr "]"                    (* index *)
               | "[" range "]"                   (* range index a[lo..hi], a shared slice, §4.3, Q106, Q134 *)
               | "." ident                       (* field or method *)
               | "." int_literal                 (* tuple field t.0, §4.3d *)
               | "{" [ field_init_list ] "}"     (* struct literal; not in expr_nostruct *)
               | "?" ;                           (* propagation, errors.md §2.2 *)
```

`bit_level` is one of the three chains: a chain with one operand is just that operand, and a second, different bitwise operator at the same level is an error, not a parse of another chain (Q105).

**Range borrows** (Q106, Q134). A range index `postfix_level "[" range "]"` is a postfix operator, so `a[0..n].len` and `s[lo..hi].len` parse without parentheses. A bare range index, or `&` applied to an operand whose last postfix operator is a range index, forms a shared slice of the place `a`. `^` applied to such an operand forms an exclusive slice (`slice_mut`) of `a`. In both cases the prefix borrows the place, never a temporary slice. Because prefix operators bind tighter than `as`, `&x as dyn_ref(a, Shape)` is `(&x) as dyn_ref(a, Shape)` and `-x as T` is `(-x) as T`.

```
range          = [ range_bound ] range_op [ range_bound ] ;
range_op       = ".." | "..=" ;
range_bound    = lor_level ;                                       (* no "or" without parentheses, §7.1 *)

primary        = literal
               | path
               | "(" expr ")"                                      (* grouping *)
               | "(" expr "," expr { "," expr } [ "," ] ")"        (* tuple, Q108 *)
               | array_literal
               | closure
               | if_expr | match_expr | block | unsafe_block
               | start_expr | spawn_expr | scope_block | select_expr
               | when_form | quote_form
               | splice
               | quantifier                                        (* §2.9, Q151 *)
               | "sizeof" "(" type ")" | "alignof" "(" type ")"    (* type argument only, result usize, §7.1, Q146 *)
               | dyn_literal ;                                     (* dynamic files only *)

literal        = int_literal | float_literal | duration_literal | char_literal
               | string_literal | "true" | "false" | "null" ;

array_literal  = "[" [ array_elems ] "]" ;                       (* [e1, ..., eK], §4.3, Q164 *)
array_elems    = ".." | expr { "," expr } [ "," [ ".." [ "," ] ] ] ;  (* a trailing ".." zero-fills the rest *)
field_init_list = field_init { "," field_init } [ "," ] ;
field_init     = ident ":" expr ;
expr_list      = expr { "," expr } [ "," ] ;

start_expr     = "start" expr ;                                    (* concurrency.md §2 *)
spawn_expr     = "spawn" expr ;
select_expr    = "select" "{" { select_arm } "}" ;               (* contextual, concurrency.md §5.5, Q125 *)
select_arm     = [ pattern "=" ] select_op "=>" block ;
select_op      = postfix_level                                     (* a .recv() or .send(v) method call *)
               | "timeout" "(" expr ")" | "cancelled" | "default" ;

dyn_literal    = "list" "[" [ expr_list ] "]"
               | "map" "{" [ map_entry { "," map_entry } [ "," ] ] "}" ;   (* dyn.md §3, Q101 *)
map_entry      = expr ":" expr ;
```

A compile-time call is not a separate production: a call `name(args)` whose callee resolves to a `comptime fn` (§3.1) is parsed as a `postfix_level` call and expanded during name resolution (§2.2).

**Condition position.** `expr_nostruct` is `expr` with one change: at its top level (outside parentheses, brackets and argument lists) the postfix operator `"{" [ field_init_list ] "}"` is not available, so a `{` after a path or call ends the expression and opens the following block (§8.3, Q103).

**Closures.**

```
closure        = "(" [ closure_params ] ")" [ capture_list ] [ "->" type ] "=>" ( block | expr ) ;
closure_params = closure_param { "," closure_param } [ "," ] ;
closure_param  = [ "var" ] ident [ ":" type ] ;
capture_list   = "use" "[" [ capture { "," capture } [ "," ] ] "]" ;   (* §7.6, Q107 *)
capture        = [ "&" | "^" ] ident ;
```

A parenthesised group followed by `use`, `->` or `=>` is a `closure` parameter list; otherwise it is a grouping or a tuple (Q107, Q108).

### 2.9 Call arguments

```
arg_list       = arg_term { "," arg_term } [ "," ] ;
arg_term       = expr | type ;                      (* parsed as one neutral term, §4.2, Q109 *)
```

**Quantifiers (Q151).** The binder form `x: T` is not an `arg_term`, so the two prelude quantifiers have their own primary:

```
quantifier     = ( "exists" | "forall" ) "(" ident ":" type "," expr ")" ;
```

`exists` and `forall` are contextual words (language.md §1.4, Q112): they begin a `quantifier` only when immediately followed by `(`; elsewhere they are ordinary identifiers, and since Q86 (E209) forbids any other declaration of them, a `(` after one is always a quantifier. The body `expr` must be a `prop` and may itself be a quantifier (they nest). A quantifier outside a proposition context is the existing error for a proposition used at run time (or E503). `exists_intro` and `exists_elim` stay ordinary prelude functions called with `arg_list`.

A parser reads each argument as a neutral term that covers both the `expr` and the `type` forms (`&X`, `^X`, `(A, B)`, a name, `name(args)`, `[N]T`); the term is elaborated in the kind of the parameter it binds to once the callee is resolved. A form that is only a type (`[]T`, `fn_type`, `_`) is a type argument; a form that is only an expression is a value argument.

### 2.10 Compile-time special forms

```
when_form      = "when" "(" const_expr ")" block [ "else" ( when_form | block ) ] ;   (* §3.4, Q110 *)
quote_form     = "quote" "{" token_tree "}" ;                                        (* §3.5, Q110 *)
token_tree     = { token_except_delims | splice
                 | "(" token_tree ")" | "[" token_tree "]" | "{" token_tree "}" } ;
const_expr     = expr ;                             (* evaluated at compile time, §3.2 *)
const_expr_list = const_expr { "," const_expr } ;
```

The branches of a `when_form` that are not taken are read only as balanced token trees (§3.4). A `token_tree` must be balanced; the body of a `quote_form` is parsed in the category the context requires when the quote is built (§3.5).

---

## 3. Disambiguation notes

These rules decide every place where the context-free grammar above has two readings:

1. **Struct literal or block** (Q103): in a condition position (`cond_expr`) a `{` after a path or call opens the block; write a struct literal there in parentheses.
2. **Bitwise chains** (Q105): `a | b & c` has no parse; parentheses are required when two different bitwise operators meet at level 7.
3. **Range indexing** (Q106, Q134): `a[lo..hi]` is a postfix range index. `^a[lo..hi]` and `&a[lo..hi]` apply the prefix to that range index and borrow the place `a` (an exclusive or shared slice), never a temporary; a range appears only inside `[ ]` in range indexing, in `for i in range`, and in range patterns.
4. **Closure, tuple or grouping** (Q107, Q108): after the `)` of a parenthesised group, `use`, `->` or `=>` makes it a closure parameter list; otherwise two or more comma-separated elements make a tuple and one element is a grouping. In type position, a parenthesised list followed by `->` is a function type, otherwise a tuple type or a grouping.
5. **Array literal or array type** (Q107, Q164): a `[` at the start of an expression begins an array literal `[e1, ..., eK]`; capture lists come only after a closure's parameters (`use [...]`). As a call argument (Q109), `[N]T` (a type term follows the `]`) is an array type and `[e]` alone is a one-element array literal. A `..` element is legal only as the last element.
6. **Type or value argument** (Q109): call arguments are neutral `arg_term`s elaborated by the callee's parameter kinds.
7. **`when` and `quote`** (Q110): both are special forms with their own productions, never ordinary calls.
8. **Prefix `^` and `&`**: in expression position they are borrow operators; in type position they are the borrow type sugar `&T` and `^T` (§4.2). Binary `^` and `&` are the bitwise operators.
9. **Prefix `*` and binary `*`**: a `*` at the start of an operand is a dereference; between operands it is multiplication.
10. **`or`**: in type position `T or E` is `Result(T, E)`; in expression position `e or f` is the level-11 fallback. Neither chains without parentheses.
11. **`test`**: at item start, `test string_literal block` is a test item; after `by`, `test(D)` is a discharge mode.
12. **`list` and `map`**: only in a dynamic file, and only immediately before `[` or `{`, they begin a `dyn_literal`.
13. **Struct pattern or name in a binder** (§2.6, §6.1): in a `const`/`var` binder, a `path` immediately followed by `{` is a `struct_pattern`; a `path` not followed by `{` is a single binder name, and `(` begins a tuple binder. A struct pattern in a binder must be irrefutable (semantic rule, E300).
