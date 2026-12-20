// spec/lib/meta.md §5.9 (Q199): type_of is the checked type of a value
// expression, typed but never evaluated, and region-elided exactly like
// typeof.  A call in argument position is typed, not run.
use m = include("../../std/meta.sc");

var G: i32 = 3;
var A: [3]i32 = [1, 2, 3];

comptime fn boom() -> i32 {
    error("type_of must not evaluate its argument");
    return 0;
}

comptime fn name_of(e: expr) -> str(static) {
    const U: type = m.type_of(e);
    return m.type_name(U);
}

comptime fn is_i32(e: expr) -> bool {
    const U: type = m.type_of(e);
    return m.type_name(U) == "i32";
}

m.static_assert(name_of(boom()) == "i32", "a call is typed, not evaluated");
m.static_assert(name_of(1 + 2) == "i32", "literal arithmetic");
m.static_assert(name_of("hi") == "str", "str views print as str");
m.static_assert(name_of(&G) == "ref(_, i32)", "shared borrow region elided");
m.static_assert(name_of(^G) == "mut(_, i32)", "exclusive borrow region elided");
m.static_assert(name_of(A[..]) == "[]i32", "slice");
m.static_assert(is_i32(1 + 2), "i32");
m.static_assert(!is_i32("hi"), "the found type is what type_of reports");

fn main() -> i32 { return 0; }
