// expect: E614 line 6
// ISS-218: parsed text is not a quote; splices are off, so `$x` is E614.
use m = include("../../std/meta.sc");

comptime fn bad() -> i32 {
    const T = m.parse("$x", m.Cat.Expr);
    return m.category(T) == m.Cat.Expr;
}

const X: i32 = bad();

fn main() -> i32 {
    return X;
}
