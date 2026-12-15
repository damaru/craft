// expect: E614 line 6
// ISS-218: an item where an expression was asked for is E614.
use m = include("../../std/meta.sc");

comptime fn bad() -> i32 {
    const T = m.parse("struct S { x: i32 }", m.Cat.Expr);
    return m.category(T) == m.Cat.Expr;
}

const X: i32 = bad();

fn main() -> i32 {
    return X;
}
