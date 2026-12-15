// expect: E308 line 10 col 22
// `category`/`fits` need a token.  Inside a `comptime fn` a `token` argument that names
// a const denotes the const's value (Q48: syntax is unevaluated only when it is
// written out), and an i32 is not a token: E308.
use m = include("../../std/meta.sc");

const N: i32 = 3;

comptime fn wrong() -> bool {
    return m.category(N) == m.Cat.Expr;
}

m.static_assert(wrong(), "not a token");

fn main() -> i32 {
    return 0;
}
