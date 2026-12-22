// std/meta: compile-time reflection and syntax helpers (M2e e17, ISS-140).
// Each function is an intrinsic the compiler evaluates; see ct/meta_str.c,
// ct/meta_tok.c, ct/meta_types.c, ct/meta_pos.c, ct/meta_assert.c and
// ct/meta_cat.c.
// The refinement parameters (`expr`, `ident`, ...) and `str(static)` are
// compiler-provided unit signatures: they are syntax for `comptime fn` code and
// compile-time-only types, never lowered to C.


pub enum TypeKind {
    Bool, Int, Float, Char, Str, Array, Slice, Tuple,
    Ptr, Own, Gc, Ref, Mut, Fn, DynRef, DynMut, DynOwn,
    Struct, PlainEnum, TaggedEnum, Union, Opaque, Param
}
pub enum ParamKind { Type, Lifetime, Const }
pub enum TokenKind {
    Ident, Literal, Keyword, Punct, Group,
    Expr, Stmt, Decl, Type, Pattern, Block
}

// The category of a token: the grammar position its syntax occupies.  The
// variants mirror the compiler's internal ParseCat values, in that order:
// PC_EXPR, PC_TYPE, PC_STMT, PC_STMTS, PC_ITEM, PC_ITEMS, PC_BLOCK,
// PC_PATTERN, PC_IDENT.  `Stmts` is a statement *list* (PC_STMTS), which the
// compiler groups with PC_STMT but keeps distinct; `None` is the value for a
// token that carries no category at all: PC_FILE, the internal comma-list
// categories (arguments, parameters, arm lists, field initialisers, ...) and a
// token born from a value rather than from written syntax, which has no
// category until a position gives it one.
//
// `category` reports the token's own category and is for messages;
// `fits` is what a decision must use, because the compiler's compatibility
// rule is not equality: an identifier fits every category, a block fits an
// expression, Item and Items fit each other, and "no category" fits
// everything (an unknown category is not a mismatch).
pub enum Cat {
    Expr, Type, Stmt, Stmts, Item, Items, Block, Pattern, Ident, None
}

pub struct Field   { pub name: str(static), pub id: ident, pub ty: type, pub index: usize, pub is_pub: bool }
pub struct Variant { pub name: str(static), pub id: ident, pub tag: usize, pub value: u64, pub payload: []type }
pub struct Param   { pub name: str(static), pub id: ident, pub kind: ParamKind }
pub struct Location { pub file: str(static), pub line: u32, pub col: u32 }

pub comptime fn kind_of(T: type) -> TypeKind;
pub comptime fn type_name(T: type) -> str(static);
pub comptime fn offset_of(T: type, field: ident) -> usize;
pub comptime fn fields_of(T: type) -> []Field;
pub comptime fn variants_of(T: type) -> []Variant;
pub comptime fn underlying_of(E: type) -> type;
pub comptime fn params_of(T: type) -> []Param;
pub comptime fn uses_param(T: type, P: Param) -> bool;
pub comptime fn concat(parts: ...expr) -> str(static);
pub comptime fn token_kind(t: token) -> TokenKind;
pub comptime fn children(t: token) -> []token;
pub comptime fn ident_text(t: token) -> str(static);
pub comptime fn literal_text(t: token) -> str(static);

// Token categories.  `category(e)` is the token's exact category, `fits(e, c)`
// the compiler's own answer to "may this token stand where a C is wanted",
// and `cat_name(c)` the spelling for a diagnostic:
//   error(concat("expected an expression, found ", cat_name(category(e))));
pub comptime fn category(t: token) -> Cat;
pub comptime fn fits(t: token, c: Cat) -> bool;
pub comptime fn cat_name(c: Cat) -> str(static);
// `fits` is also the answer to "would this parse as X", so there is no
// `is_expr`/`is_type`/`is_item` spelling: `fits(e, Cat.Expr)` is is_expr,
// `fits(e, Cat.Type)` is is_type, `fits(t, Cat.Item)` is is_item.  A second
// name for the same rule would only let the two drift apart (ISS-147).

// The checked type of a value expression, typed but not evaluated (Q199).
// The result is region-elided, so `ref(_, T)` comes back as `ref(_, T)`'s
// elided form and two lifetimes never defeat an equality:
//   static_assert(type_of(e) == i32, "expected i32");
pub comptime fn type_of(e: expr) -> type;

// Recoverable failure (ISS-147).  `try_eval` evaluates its argument under the
// same fuel and depth budget as any compile-time code, but a *trap* (error(),
// a meta misuse, an arithmetic trap) comes back as `Option.None` instead of
// aborting, and `last_error()` then holds the diagnostic's text so the macro
// can re-raise it with its own context:
//   if try_eval(e) == Option.None {
//       error(concat("expected i32: ", last_error()));
//   }
// Fuel (E600) and depth exhaustion stay fatal: hiding an unbounded expansion
// is worse than a hard error.
pub comptime fn try_eval(e: expr) -> Option(token);
pub comptime fn last_error() -> str(static);

pub comptime fn column() -> u32;
pub comptime fn text_of(e: token) -> str(static);
pub comptime fn static_assert(cond: expr, msg: str) -> token;
// The same intrinsic under the shorter name a library exports; returns the
// empty token, so it expands to nothing in item or statement position.
pub comptime fn assert(cond: expr, msg: str) -> token;

// Compile-time strings and identifier construction (§5.7, Q168).  `ident` is
// the one supported way to make a caller-visible name: a spliced `meta.ident`
// result counts as a spliced name (Q152), while a literal name in a quote
// stays private to the expansion.
pub comptime fn ident(s: str) -> ident;
pub comptime fn to_text(v: expr) -> str(static);
pub comptime fn to_hex(v: expr) -> str(static);
pub comptime fn bytes(s: str) -> expr;
pub comptime fn from_bytes(b: expr) -> str(static);

// Syntax from text and compile-time evaluation (ISS-218, §5.11).
//   parse(text, cat): lex and parse `text` as exactly one fragment of `cat`
//     (Expr, Type, Stmt, Item or Pattern), with splices off (`$` is E614) and
//     no intrinsic declarations.  Anything else is E614 at the call site,
//     naming the generated line, column and reason.  Every call gets a fresh
//     hygiene origin, so names declared in parsed text are private to the
//     expansion and free names resolve at the enclosing macro's definition
//     site; use `ident` for a name the caller must see.
//   eval(t): evaluate one expression at compile time, at the definition site
//     of the enclosing `comptime fn` (its unit, never its local frame).  The
//     result is a materialisable value or a token; a struct, tuple or
//     payload-carrying enum value is E605.  Fuel and depth are shared with
//     the enclosing expansion; nesting past `--ct-eval-depth` (default 32) is
//     E616.  Only parsed or quoted tokens are accepted.
pub comptime fn parse(text: str, cat: Cat) -> token;
pub comptime fn eval(t: token) -> expr;
// The ordinary helper, not an intrinsic: eval of one expression of text.
pub comptime fn eval_text(s: str) -> expr { return eval(parse(s, Cat.Expr)); }

pub comptime fn embed(path: expr) -> expr;
pub comptime fn embed_str(path: expr) -> expr;

// Compile-time-only growable sequence of hygiene-preserving syntax fragments
// (spec/proposals/meta-tokens-sequence-builder.md).  Each element is a token
// value with its own origins/spans; splicing a Tokens value into a quote
// sequence position contributes its elements in order.
pub struct Tokens;
pub comptime fn Tokens.new() -> Tokens;
pub comptime fn Tokens.push(self: ^Tokens, t: token) -> void;
pub comptime fn Tokens.extend(self: ^Tokens, other: Tokens) -> void;
pub comptime fn Tokens.len(self: &Tokens) -> usize;
pub comptime fn Tokens.is_empty(self: &Tokens) -> bool;
pub comptime fn Tokens.as_slice(self: &Tokens) -> []token;

// Wrap the quote body of `block! { ... }` as one lexical block without
// adding a second pair of braces; preserves each element's provenance.
pub comptime fn block(body: token) -> stmt;
