// mode: run
// exit: 71
// q: Q152
// ISS-663: `match` over an enum variant path in compile-time code.  The
// reported reproduction
//   comptime fn f() -> i32 { match E.B { E.A => { return 1; } E.B => { return 2; } } }
// already evaluates on master: evaluating the path E.B yields a CV_ENUM value
// (interp_expr.c eval_name_value over the variant's parent enum) and the
// pattern E.A/E.B is HP_VARIANT, which matches the parent enum and variant
// index against that value (interp_pat.c pat_match), so the first arm
// mismatches and the second matches.  This fixture pins the reported path
// reproduction and every shape a token-walking macro uses:
//   path_stmt()        exact repro: `match E.B` statement match         -> 2
//   path_expr()        exact repro: `match E.B` expression match        -> 4
//   stmt(E.B)          statement match, E.A arm falls through to E.B  -> 2
//   expr_fall(E.B)     expression match, same fall-through            -> 2
//   expr_default(E.B)  no enum arm matches, the `_` default catches it-> 20
//   payload(P.X(3))    payload variant pattern binds its payload      -> 30
//   lit_count(Q_SUM)   match on meta.token_kind: a + 1 has one Ident
//                      (10) and one Literal (1)                        -> 11
// main sums them to 71.
use m = include("../../std/meta.sc");

enum E: i32 { A = 1, B = 2 }
enum P { X(i32), Y }

const Q_SUM: token = quote { a + 1 };

comptime fn stmt(k: E) -> i32 {
    var r: i32 = 0;
    match k {
        E.A => { r = 1; }
        E.B => { r = 2; }
    }
    return r;
}

comptime fn expr_fall(k: E) -> i32 {
    return match k {
        E.A => 1,
        E.B => 2
    };
}

comptime fn path_stmt() -> i32 {
    match E.B {
        E.A => { return 1; }
        E.B => { return 2; }
    }
}

comptime fn path_expr() -> i32 {
    return match E.B {
        E.A => 3,
        E.B => 4
    };
}

comptime fn expr_default(k: E) -> i32 {
    return match k {
        E.A => 10,
        _ => 20
    };
}

comptime fn payload(x: P) -> i32 {
    return match x {
        P.X(n) => n * 10,
        P.Y => 7
    };
}

comptime fn lit_count(t: token) -> i32 {
    var n: i32 = 0;
    const ks = m.children(t);
    var i: usize = 0;
    while i < ks.len {
        match m.token_kind(ks[i]) {
            m.TokenKind.Ident => { n = n + 10; }
            m.TokenKind.Literal => { n = n + 1; }
            _ => { }
        }
        i = i + 1;
    }
    return n;
}

const A: i32 = stmt(E.B);
const B: i32 = expr_fall(E.B);
const C: i32 = expr_default(E.B);
const D: i32 = payload(P.X(3));
const F: i32 = lit_count(Q_SUM);
const G: i32 = path_stmt();
const H: i32 = path_expr();

fn main() -> i32 {
    return A + B + C + D + F + G + H;
}
