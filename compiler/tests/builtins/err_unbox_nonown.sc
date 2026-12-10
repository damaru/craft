// expect: E300 line 5 col 17
// q: Q86
fn f() -> i32 {
    const x: i32 = 0;
    return unbox(x);
}
