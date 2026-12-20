// mode: run
// A name in a `comptime fn` body resolves in that body's block, not in the caller
// scope the expansion builds the call site in (Q152).  `type_of(x)` therefore
// types the body's own parameter `x`; the token it receives carries the body
// block as its definition site, which is what type_of builds the argument in.
use m = include("../../std/meta.sc");

comptime fn nm(x: i32) -> bool {
    return m.type_name(m.type_of(x)) == "i32";
}

comptime fn nm_u64(x: u64) -> bool {
    return m.type_name(m.type_of(x)) == "u64";
}

m.static_assert(nm(1), "type_of of a comptime fn parameter");
m.static_assert(nm_u64(1), "type_of of a u64 comptime fn parameter");

fn main() -> i32 {
    return 0;
}
