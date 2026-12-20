// mode: run
// underlying_of: the underlying type of an enum declared `enum E: T`; the
// result is a type and needs a `const U: type` binding inside a `comptime fn` to be
// consumed by another query.
use m = include("../../std/meta.sc");

enum Code: u16 {
    Ok,
}

comptime fn underlying_kind(T: type) -> m.TypeKind {
    const U: type = m.underlying_of(T);
    return m.kind_of(U);
}

comptime fn underlying_name(T: type) -> str(static) {
    const U: type = m.underlying_of(T);
    return m.type_name(U);
}

m.static_assert(underlying_kind(Code) == m.TypeKind.Int, "underlying_of kind");
m.static_assert(underlying_name(Code) == "u16", "underlying_of name");

fn main() -> i32 {
    return 0;
}
