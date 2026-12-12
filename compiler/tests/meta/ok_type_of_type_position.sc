// spec/lib/meta.md §5.9: a type_of result is usable "wherever a compile-time
// `type` is" and "printing one is type_name".  `type_name`'s parameter is a
// `T: type`, so a type-valued call written there binds the type the call
// evaluates to, not the syntax of the call's own name.
use m = include("../../std/meta.sc");

var G: i32 = 3;

m.static_assert(m.type_name(m.type_of(G)) == "i32", "print a type_of result");

fn main() -> i32 { return 0; }
