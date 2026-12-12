// spec/lib/meta.md §5.9 names `sizeof(meta.type_of(x))` as an intended use of
// type_of: the query's result is a compile-time `type` value, and sizeof lays
// out the type it holds rather than reading `type_of(x)` as a type name.
use m = include("../../std/meta.sc");

var G: i32 = 3;

const N: usize = sizeof(m.type_of(G));

fn main() -> i32 { return (N - 4) as i32; }
