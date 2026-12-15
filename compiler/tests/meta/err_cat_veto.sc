// expect: E601 line 16 col 14
// ISS-147 acceptance: a macro receives a wrong-category token, does NOT abort
// with a compiler-internal message, and emits its own diagnostic naming the
// expected and the actual category.  `fits` is the decision and `cat_name`
// spells what was found: the `-> stmt` macro's result is a statement, and
// `require_expr` says so instead of letting a later pass complain.  The guard
// returns the empty token, so the call expands to zero statements.
use m = include("../../std/meta.sc");

comptime fn a_stmt() -> stmt {
    return quote { return 1; };
}

comptime fn require_expr(e: token) -> token {
    if !m.fits(e, m.Cat.Expr) {
        error(m.concat("expected an expression, found ", m.cat_name(m.category(e))));
    }
    return m.assert(true, "");
}

comptime fn check_it(k: i32) -> token {
    const T: token = a_stmt();
    return require_expr(T);
}

fn main() -> i32 {
    check_it(1);
    return 0;
}
