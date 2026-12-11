// std/meta: compile-time reflection and syntax helpers (M2e e17).
// Each function is an intrinsic the compiler evaluates; see ct/meta_str.c,
// ct/meta_tok.c and ct/meta_types.c.
//
// Not declared yet: the strings, embed and the structure queries whose
// signatures need `str(static)`, `expr`, `ident` or `type` as a value type,
// and the functions gated on meta_pos.c/meta_assert.c.  This front end
// accepts `type` only as a generic parameter kind (`T: type`) and rejects
// `str(static)`, `expr`, `ident`, and `type` in return or field position, so
// Field/Variant/Param and the §5.2 signatures cannot load yet; the
// meta_types.c intrinsics are registered and wait for those declarations.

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
