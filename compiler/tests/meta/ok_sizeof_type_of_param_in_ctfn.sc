// mode: run
// `sizeof` of a type computed inside a `comptime fn` body: the body's parameter is
// what `type_of` types, both through a `const U: type` binding and directly.
// The direct form used to work only because size_operand_value rebound the
// interpretation scope to the body block; the scope now comes from the same
// definition-site rule (ct_syntax_scope) as every other build of body syntax.
use m = include("../../std/meta.sc");

comptime fn sz(x: i32) -> usize {
    const U: type = m.type_of(x);
    return sizeof(U);
}

comptime fn sz_u64(x: u64) -> usize {
    const U: type = m.type_of(x);
    return sizeof(U);
}

comptime fn sz_direct(x: u32) -> usize {
    return sizeof(m.type_of(x));
}

m.static_assert(sz(1) == 4, "sizeof(type_of(i32 parameter))");
m.static_assert(sz_u64(1) == 8, "sizeof(type_of(u64 parameter))");
m.static_assert(sz_direct(1) == 4, "sizeof of type_of directly");

fn main() -> i32 {
    return 0;
}
