// mode: run
// exit: 42
// ISS-218: meta.eval(meta.parse("2 * 21", Cat.Expr)) is the integer 42, in a
// comptime fn, a top-level const and expression position; eval_text is the
// ordinary one-line helper.  42 + 42 + 42 - 84 = 42.
use m = include("../../std/meta.sc");

comptime fn f() -> i32 {
    return m.eval(m.parse("2 * 21", m.Cat.Expr));
}

const A: i32 = f();
const B: i32 = m.eval(m.parse("40 + 2", m.Cat.Expr));

fn main() -> i32 {
    const c: i32 = m.eval_text("6 * 7");
    return A + B + c - 84;
}
