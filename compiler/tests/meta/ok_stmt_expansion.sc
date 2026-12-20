// mode: run
// A `comptime fn` whose result is a token refinement expands where the call stands,
// and a call written as a STATEMENT is the case every `require_expr`-style
// helper needs.  An empty token (what a holding `assert` returns) must expand
// to ZERO statements: before this, the statement call site fell through to the
// expression-position build and reported
//   `E605: compile-time function 'chk' produced no expression`
// even though the same call worked at item and at expression position.  A
// quote of several statements (`-> stmt`) expands to each of them.
use m = include("../../std/meta.sc");

comptime fn chk(a: i32) -> token {
    return m.assert(a > 0, "negative");
}

comptime fn two() -> stmt {
    return quote {
        const first: i32 = 1;
        const second: i32 = 2;
    };
}

// Expression position: a `-> expr` macro is unaffected.
comptime fn dbl(e: expr) -> expr {
    return quote { $e + $e };
}

// Item position: the empty token expands to no items.
chk(3);

fn main() -> i32 {
    // Statement position: no statement at all.
    chk(3);
    // Statement position, several statements: a block of them.
    two();
    // Expression position: the spliced expression is an ordinary value.
    const v: i32 = dbl(21);
    return v - 42;
}
