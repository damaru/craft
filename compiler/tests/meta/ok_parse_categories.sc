// mode: run
// ISS-218: meta.parse accepts exactly the five categories Expr, Type, Stmt,
// Item and Pattern, and each returns a token with that category.
use m = include("../../std/meta.sc");

comptime fn cats() -> bool {
    const e = m.parse("1 + 2", m.Cat.Expr);
    const t = m.parse("i32", m.Cat.Type);
    const s = m.parse("const x: i32 = 1;", m.Cat.Stmt);
    const i = m.parse("fn g() -> i32 { return 1; }", m.Cat.Item);
    const p = m.parse("Some(x)", m.Cat.Pattern);
    return m.category(e) == m.Cat.Expr &&
           m.category(t) == m.Cat.Type &&
           m.category(s) == m.Cat.Stmt &&
           m.category(i) == m.Cat.Item &&
           m.category(p) == m.Cat.Pattern;
}

m.static_assert(cats(), "meta.parse categories");

fn main() -> i32 {
    return 0;
}
