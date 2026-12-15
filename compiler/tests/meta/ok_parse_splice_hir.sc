// dump: hir
// ISS-218: meta.parse returns a token for a computed expression, and a quote
// that splices it compiles; the HIR carries the expression itself, not a call.
use m = include("../../std/meta.sc");

comptime fn one() -> expr {
    const T = m.parse("1 + 2", m.Cat.Expr);
    return quote { $T };
}

const X: i32 = one();

fn main() -> i32 {
    return X;
}
