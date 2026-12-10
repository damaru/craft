// expect: E300 line 5 col 19
// q: Q115
fn f() -> void {
    var x: i32 = 0;
    volatile_write(x, 1);
}
