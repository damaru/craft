// expect: E300 line 5 col 25
// q: Q115
fn f() -> i32 {
    var x: i32 = 0;
    return volatile_read(x);
}
