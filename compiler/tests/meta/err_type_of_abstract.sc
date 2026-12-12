// expect: E609 line 18 col 27
// xfail: unreachable today -- an expansion runs while a body is BUILT, before
// the typer has given the caller's parameter a type: `x` here has none yet, so
// the argument reports E399 at its own position instead of the E609 a
// parameter-typed TY_PARAM would produce.  The E609 check is implemented in
// ct/meta_typeof.c; it fires the moment a TY_PARAM reaches it, which needs
// either M4's generic body checking or a caller-local type at build time.
// spec/lib/meta.md §5.9: an argument that depends on an abstract item
// parameter is E609.
use m = include("../../std/meta.sc");

fn @probe(e: expr) -> bool {
    const U: type = m.type_of(e);
    return m.type_name(U) == "T";
}

fn f(T: type, x: T) -> i32 {
    m.static_assert(probe(x), "abstract parameter");
    return 0;
}

fn main() -> i32 { return f(i32, 1); }
