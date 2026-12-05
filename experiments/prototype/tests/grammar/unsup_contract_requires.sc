// expect: E499 line 2
fn f(x: i32) -> i32 requires(x > 0) { return x; }
