// mode: run
// exit: 0
// q: Q167 Q48
// rules.md §B.1 and p4a's CM-C1 rest fix: a `token` argument that does *not*
// already hold a token value is the argument's own syntax, so `f(n)` with
// `const n: i32` passes the identifier `n` and `children` of it is one node.
// The build-time boundary (expand_call.c's token_arg_value) has always done
// this; the interpreter boundary evaluated the name instead and rejected it
// with E308 "compile-time argument is not a token", both for a rest element
// (rest_elem) and for a fixed parameter (make_arg).  The two must agree, and
// the same rule must hold through a rest element and through a fixed one.
use m = include("../../std/meta.sc");

comptime fn fixed(t: token) -> i32 {
    return m.children(t).len;
}

comptime fn rest(xs: ...token) -> i32 {
    return m.children(xs[0]).len;
}

comptime fn probe() -> i32 {
    const n: i32 = 3;
    const A: i32 = fixed(n);
    const B: i32 = rest(n);

    return A - B;
}

fn main() -> i32 {
    return probe() + fixed(1 + 2) - rest(1 + 2);
}
