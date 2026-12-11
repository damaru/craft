// expect: E200 line 2 file dep.sc
// q: Q188
use d = include("dep.sc");

fn main() -> i32 {
    return d.bad(1);
}
