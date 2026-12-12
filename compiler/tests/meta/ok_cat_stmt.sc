// Statement position: a `fn @` whose declared result type is the refinement
// `stmt` yields a token of the statement category.  `Stmt` and `Stmts` are
// distinct categories of one class, so they fit each other (and a block), but
// not an expression.
//
// The token is only inspected: expanding a `-> stmt` macro in a statement
// position is a separate, older limitation (E605 on master too), so what a
// call in that position does is not what this fixture pins down.
use m = include("../../std/meta.sc");

fn @a_stmt() -> stmt {
    return quote {
        var k: i32 = 1;
        k = k + 1;
    };
}

fn @stmt_ok() -> bool {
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
