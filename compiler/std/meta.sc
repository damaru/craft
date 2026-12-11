// std/meta: compile-time reflection and syntax helpers (M2e e17).
// Each function is an intrinsic the compiler evaluates; see ct/meta_str.c and
// ct/meta_tok.c.
//
// Not declared yet: the strings, embed and reflection queries whose
// signatures need `str(static)`, `expr`, `ident` or `type`, and the functions
// gated on meta_types.c/meta_pos.c/meta_assert.c.  The front end does not
// accept those type names and those intrinsics do not exist at this commit;
// declaring them now would not load.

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

pub fn @concat(parts: ...expr) -> str;
pub fn @token_kind(t: token) -> TokenKind;
pub fn @children(t: token) -> []token;
pub fn @ident_text(t: token) -> str;
pub fn @literal_text(t: token) -> str;
