// mode: run
// exit: 0
// ISS-660 negative check: a non-literal does not compare equal to
// TokenKind.Literal (and a literal does not compare equal to Ident/Expr),
// so the walk in ok_token_kind_walk.sc counts only real literals.
use m = include("../../std/meta.sc");

comptime fn is_lit(t: token) -> bool {
    return m.token_kind(t) == m.TokenKind.Literal;
}

comptime fn negatives_ok() -> bool {
    const Q_SUM: token = quote { a + 1 };
    return is_lit(1.5) && is_lit(42) && is_lit("s") &&
           !is_lit(1 + 2) && !is_lit((1 + 2)) &&
           m.token_kind(1.5) != m.TokenKind.Ident &&
           m.token_kind(1.5) != m.TokenKind.Expr &&
           m.token_kind((1 + 2)) == m.TokenKind.Group &&
           m.token_kind(Q_SUM) != m.TokenKind.Literal;
}

m.static_assert(negatives_ok(), "non-literals are not Literal");

fn main() -> i32 {
    return 0;
}
