// xfail: C-style for is not typed yet: HIR drops the step and stores the init as a statement (internal E399)
fn g(n: i32) -> i32 {
    var s: i32 = 0;
    for (var i: i32 = 0; i < n; i += 1) {
        s += i;
    }
    return s;
}
