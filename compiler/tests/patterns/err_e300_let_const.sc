// expect: E300 line 4 col 11
// q: Q31
fn f(t: (i32, i32)) -> i32 {
    const (a, 0) = t;
    return a;
}
