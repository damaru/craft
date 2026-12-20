// mode: run
// Statement position: a `comptime fn` whose declared result type is the refinement
// `stmt` yields a token of the statement category.  `Stmt` and `Stmts` are
// distinct categories of one class, so they fit each other (and a block), but
// not an expression.
//
// This fixture inspects the token only; the expansion side of a call in
// statement position is `ok_stmt_expansion.sc` (the E605 this note used to
// record is fixed, ISS-147).
use m = include("../../std/meta.sc");

comptime fn a_stmt() -> stmt {
    return quote {
        var k: i32 = 1;
        k = k + 1;
    };
}

comptime fn stmt_ok() -> bool {
    return m.category(a_stmt()) == m.Cat.Stmt &&
           m.category(a_stmt()) != m.Cat.Stmts &&
           m.fits(a_stmt(), m.Cat.Stmt) &&
           m.fits(a_stmt(), m.Cat.Stmts) &&
           m.fits(a_stmt(), m.Cat.Block) &&
           !m.fits(a_stmt(), m.Cat.Expr) &&
           m.cat_name(m.category(a_stmt())) == "statement";
}

m.static_assert(stmt_ok(), "a quote of statements");

fn main() -> i32 {
    return 0;
}
