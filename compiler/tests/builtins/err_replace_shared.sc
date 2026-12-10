// expect: E300 line 5 col 19
// q: Q78
fn f() -> i32 {
    var a: i32 = 0;
    return replace(&a, 2);
}
