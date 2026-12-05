// expect: E499 line 2
fn f(x: i32) -> i32 ensures((r) => { return true; }) { return x; }
