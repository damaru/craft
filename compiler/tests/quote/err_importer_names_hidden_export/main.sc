// expect: E204 line 6 col 13
// q: Q188
use d = include("dep.sc");

fn main() -> i32 {
    return d.helper(1);
}
