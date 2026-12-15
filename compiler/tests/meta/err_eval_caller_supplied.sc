// expect: E605 line 6
// ISS-218 (L-meta-13): eval accepts only tokens written by the macro (parsed
// or quoted), not a caller-supplied expr token resolved at the definition site.
use m = include("../../std/meta.sc");

comptime fn run(e: expr) -> i32 { return m.eval(e); }

const X: i32 = run(2 * 21);

fn main() -> i32 {
    return X;
}
