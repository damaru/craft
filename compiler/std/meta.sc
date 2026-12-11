// std/meta: compile-time reflection and syntax helpers (M2e e17).
// Each function is an intrinsic the compiler evaluates; see ct/meta_str.c,
// ct/meta_tok.c, ct/meta_types.c, ct/meta_pos.c and ct/meta_assert.c.
//
// Declarations the front end cannot accept yet, and why: a non-rest parameter
// of a refinement type (`cond: expr`) is resolved as a type and fails E200,
// `ident` is not a prelude type (E200), and `str(static)` is not parsed as a
// type (E114).  static_assert therefore takes `cond: token`, text_of already
// takes `token` per §5.6, and the reflection/embed/string intrinsics whose
// signatures need those names (Field/Variant/Param and the §5.2 forms) stay
// undeclared until the front end accepts them; the meta_types.c intrinsics
// are registered and wait for those declarations.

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

pub struct Location { pub file: str, pub line: u32, pub col: u32 }

pub fn @kind_of(T: type) -> TypeKind;
pub fn @type_name(T: type) -> str;
pub fn @concat(parts: ...expr) -> str;
pub fn @token_kind(t: token) -> TokenKind;
pub fn @children(t: token) -> []token;
pub fn @ident_text(t: token) -> str;
pub fn @literal_text(t: token) -> str;

pub fn @column() -> u32;
pub fn @text_of(e: token) -> str;
pub fn @static_assert(cond: token, msg: str) -> token;
