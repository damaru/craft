// expect: E300 line 4 col 9
// q: Q31
fn f(t: (i32, i32)) -> i32 {
    var (a, 0) = t;
    return a;
}
