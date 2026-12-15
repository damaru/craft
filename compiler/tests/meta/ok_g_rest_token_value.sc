// Q167, rules.md §B.1: a rest parameter's elements are bound exactly like a
// fixed `token` parameter's argument.  An argument that already has type
// token -- a name bound to a token value -- is passed by value, so the element
// is the quote SRC holds; the rest element used to be the one site that took
// the identifier's own syntax instead, so `meta.children` was 0 there and 3
// through a fixed parameter.  `A - B` is 0 only when the two agree.
// mode: run
// q: Q167
use m = include("../../std/meta.sc");

const SRC: token = quote { 1 + 2 };

comptime fn fixed(t: token) -> i32 {
    return m.children(t).len;
}

comptime fn rest(xs: ...token) -> i32 {
    return m.children(xs[0]).len;
}

const A: i32 = fixed(SRC);
const B: i32 = rest(SRC);

fn main() -> i32 {
    return A - B;
}
