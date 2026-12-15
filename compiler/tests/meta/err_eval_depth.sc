// expect: E616 line 6
// flags: --ct-eval-depth 1
// ISS-218: eval nesting past the limit is E616.
use m = include("../../std/meta.sc");

comptime fn inner() -> i32 { return m.eval(m.parse("1", m.Cat.Expr)); }
comptime fn outer() -> i32 { return m.eval(m.parse("inner()", m.Cat.Expr)); }

const N: i32 = outer();

fn main() -> i32 {
    return N;
}
