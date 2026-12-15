// expect: E609 line 16 col 27
// spec/lib/meta.md §5.9: an argument that depends on an abstract item
// parameter is E609.  `x: T` has no resolved Type when the expansion builds
// the argument -- a body is built before the typer types its parameters -- so
// `type_of` resolves the parameter's declared HirTy itself; the abstract `T`
// then reaches the E609 check instead of the E399 "has no type yet" that a
// missing Type produced.
use m = include("../../std/meta.sc");

comptime fn probe(e: expr) -> bool {
    const U: type = m.type_of(e);
    return m.type_name(U) == "T";
}

fn f(T: type, x: T) -> i32 {
    m.static_assert(probe(x), "abstract parameter");
    return 0;
}

fn main() -> i32 { return f(i32, 1); }
