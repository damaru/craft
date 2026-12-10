// q: Q83
// expect: E300 line 5
// xfail: value-position if is not typed yet (internal E399)
fn g(b: bool) -> i32 {
    const x: i32 = if b { 1 } else { true };
    return x;
}
