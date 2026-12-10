// xfail: for-in binder is not in HIR, so the loop variable is unresolved (E200)
fn g(n: i32) -> i32 {
    var s: i32 = 0;
    for i in 0..n {
        s += i;
    }
    return s;
}
