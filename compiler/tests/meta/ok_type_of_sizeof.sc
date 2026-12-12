// xfail: unreachable today -- spec/lib/meta.md §5.9 names
// `sizeof(meta.type_of(x))` as a use, but `sizeof` takes its value from the
// layout model by looking through a *type name*, and a type-valued
// compile-time call is not one: the current diagnostic is
// "E601: cannot compute sizeof of type 'type_of(G)' at compile time".
// `sizeof` of any type-valued const fails the same way
// (`const U: type = i32; sizeof(U)`), so this is a sema/sizeof gap, not a
// type_of one; the fix belongs to sizeof's handling of a compile-time `type`
// value, outside src/ct.  Bind the type to a const before asking for its
// size once that is supported.
use m = include("../../std/meta.sc");

var G: i32 = 3;

const N: usize = sizeof(m.type_of(G));

fn main() -> i32 { return N - 4; }
