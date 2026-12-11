// std/meta: compile-time reflection and syntax helpers (M2e e17, ISS-140).
// Each function is an intrinsic the compiler evaluates; see ct/meta_str.c,
// ct/meta_tok.c, ct/meta_types.c, ct/meta_pos.c and ct/meta_assert.c.
// The refinement parameters (`expr`, `ident`, ...) and `str(static)` are
// compiler-provided unit signatures: they are syntax for `fn @` code and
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

pub struct Field   { pub name: str(static), pub id: ident, pub ty: type, pub index: usize, pub is_pub: bool }
pub struct Variant { pub name: str(static), pub id: ident, pub tag: usize, pub value: u64, pub payload: []type }
pub struct Param   { pub name: str(static), pub id: ident, pub kind: ParamKind }
pub struct Location { pub file: str(static), pub line: u32, pub col: u32 }

pub fn @kind_of(T: type) -> TypeKind;
pub fn @type_name(T: type) -> str(static);
pub fn @offset_of(T: type, field: ident) -> usize;
pub fn @fields_of(T: type) -> []Field;
pub fn @variants_of(T: type) -> []Variant;
pub fn @underlying_of(E: type) -> type;
pub fn @params_of(T: type) -> []Param;
pub fn @uses_param(T: type, P: Param) -> bool;
pub fn @concat(parts: ...expr) -> str(static);
pub fn @token_kind(t: token) -> TokenKind;
pub fn @children(t: token) -> []token;
pub fn @ident_text(t: token) -> str(static);
pub fn @literal_text(t: token) -> str(static);

pub fn @column() -> u32;
pub fn @text_of(e: token) -> str(static);
pub fn @static_assert(cond: token, msg: str) -> token;

pub fn @embed(path: str) -> []u8;
pub fn @embed_str(path: str) -> str;
