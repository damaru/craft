// mode: run
// exit: 118
// ISS-660: token_kind returns the TokenKind enum variant (not a str), so it
// compares equal to meta.TokenKind.* and the §5.8 leaf kinds win: 1.5 is a
// Literal, a + 1 is an Expr whose children are Ident/Punct/Literal, a
// parenthesised expression is a Group, and a fn declaration is a Decl.
// A walk counts the Literal children of each quote (1 per Literal):
//   quote { a + 1 }    -> 1 literal among its children
//   quote { 1.5 }      -> 1 literal (the quote's own leaf)
//   quote { fn f() {} }-> 0 literals; the quote itself is a Group, while
//                         the same fn built as a decl is Decl (code 8)
// main returns 1*100 + 1*10 + 8 = 118.
use m = include("../../std/meta.sc");

const Q_SUM: token = quote { a + 1 };
const Q_FLOAT: token = quote { 1.5 };
const Q_FN: token = quote { fn f() {} };

comptime fn f_decl() -> decl {
    return quote { fn f() {} };
}

comptime fn lit_children(t: token) -> i32 {
    var n: i32 = 0;
    const ks = m.children(t);
    var i: usize = 0;
    while i < ks.len {
        if m.token_kind(ks[i]) == m.TokenKind.Literal {
            n = n + 1;
        }
        i = i + 1;
    }
    return n;
}

// 1 Ident, 2 Literal, 3 Keyword, 4 Punct, 5 Group, 6 Expr, 8 Decl.
comptime fn code(t: token) -> i32 {
    if m.token_kind(t) == m.TokenKind.Ident { return 1; }
    if m.token_kind(t) == m.TokenKind.Literal { return 2; }
    if m.token_kind(t) == m.TokenKind.Keyword { return 3; }
    if m.token_kind(t) == m.TokenKind.Punct { return 4; }
    if m.token_kind(t) == m.TokenKind.Group { return 5; }
    if m.token_kind(t) == m.TokenKind.Expr { return 6; }
    if m.token_kind(t) == m.TokenKind.Decl { return 8; }
    return 0;
}

comptime fn leaves_ok() -> bool {
    // Literal/number arguments need no names in scope; the Ident and Expr
    // cases are reached through the quote children instead.
    return m.token_kind(1.5) == m.TokenKind.Literal &&
           m.token_kind(f_decl()) == m.TokenKind.Decl &&
           m.token_kind(Q_SUM) == m.TokenKind.Group &&
           m.token_kind(Q_FLOAT) == m.TokenKind.Literal &&
           m.token_kind(Q_FN) == m.TokenKind.Group &&
           code(m.children(Q_SUM)[0]) == 1 &&
           code(m.children(Q_SUM)[2]) == 2;
}

m.static_assert(leaves_ok(), "leaf kinds win; enum compares equal");

const A: i32 = lit_children(Q_SUM);
const B: i32 = lit_children(Q_FLOAT);
const C: i32 = lit_children(Q_FN);
const D: i32 = code(f_decl());

fn main() -> i32 {
    return A * 100 + B * 10 + C + D;
}
