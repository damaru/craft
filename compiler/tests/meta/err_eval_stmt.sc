// expect: E605 line 6
// ISS-218: meta.eval evaluates one expression; a statement token is E605.
use m = include("../../std/meta.sc");

comptime fn bad() -> i32 {
    return m.eval(m.parse("return 1;", m.Cat.Stmt));
}

const X: i32 = bad();

fn main() -> i32 {
    return X;
}
