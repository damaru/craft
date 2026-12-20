// mode: run
// spec/lib/meta.md §5.9 names `sizeof(meta.type_of(x))` as an intended use of
// type_of and "a parameter-bound value" as a valid argument.  Inside a `comptime fn`
// a parameter has the HirTy it was declared with but no resolved Type -- a
// compile-time body is interpreted, not typed, so nothing walks its signature
// -- and `type_of` resolves that declared type on demand.  Before that, the
// sizeof of a parameter's type_of was E601 (`cannot compute sizeof of type
// 'type_of(x)'`).
use m = include("../../std/meta.sc");

comptime fn sz(x: i32) -> usize { return sizeof(m.type_of(x)); }

comptime fn wide(x: i64) -> usize { return sizeof(m.type_of(x)); }

comptime fn al(x: i64) -> usize { return alignof(m.type_of(x)); }

const A: usize = sz(7);
const B: usize = wide(7);
const C: usize = al(7);

fn main() -> i32 { return (A + B + C - 20) as i32; }
