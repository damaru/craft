// expect: E201 line 4
fn f() -> i32 {
    const a: i32 = 1;
    const a: i32 = 2;
    return a;
}
