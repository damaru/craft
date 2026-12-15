// expect: E601 line 9 col 14
// A macro that shapes its own diagnostic with type_of: it does not trap on a
// wrong type, it names what it found.
use m = include("../../std/meta.sc");

comptime fn require_i32(e: expr) -> bool {
    const U: type = m.type_of(e);
    if m.type_name(U) != "i32" {
        error(m.concat("expected i32, found ", m.type_name(U)));
    }
    return true;
}

m.static_assert(require_i32("hi"), "unreachable");

fn main() -> i32 { return 0; }
