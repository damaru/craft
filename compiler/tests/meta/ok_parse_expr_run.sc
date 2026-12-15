// mode: run
// exit: 3
// ISS-218: a parsed expression spliced by a macro is ordinary run-time code.
use m = include("../../std/meta.sc");

comptime fn one() -> expr {
    const T = m.parse("1 + 2", m.Cat.Expr);
    return quote { $T };
}

const X: i32 = one();

fn main() -> i32 {
    return X;
}
