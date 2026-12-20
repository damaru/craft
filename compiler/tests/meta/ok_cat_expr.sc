// mode: run
// A token that is an expression reports Cat.Expr and fits Cat.Expr.  The
// category is the token's own; cat_name spells it for a diagnostic.
use m = include("../../std/meta.sc");

comptime fn expr_ok(e: token) -> bool {
    return m.category(e) == m.Cat.Expr &&
           m.fits(e, m.Cat.Expr) &&
           m.cat_name(m.category(e)) == "expression";
}

m.static_assert(expr_ok(1 + 2), "1 + 2 is an expression");

fn main() -> i32 {
    return 0;
}
