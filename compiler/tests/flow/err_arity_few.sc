// expect: E300 line 4
fn f(a: i32, b: i32) -> i32 { return a + b; }
fn g() -> i32 {
    return f(1);
}
