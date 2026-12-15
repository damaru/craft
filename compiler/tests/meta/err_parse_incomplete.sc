// expect: E614 line 6
// ISS-218: an incomplete expression is E614 at the meta.parse call site.
use m = include("../../std/meta.sc");

comptime fn bad() -> i32 {
    const T = m.parse("1 +", m.Cat.Expr);
    return m.category(T) == m.Cat.Expr;
}

const X: i32 = bad();

fn main() -> i32 {
    return X;
}
