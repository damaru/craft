// expect: E300 line 5 col 9
// q: Q86
fn f() -> void {
    const x: i32 = 0;
    free(x);
}
