// q: Q83
// xfail: value-position if is not typed yet: the HIR block node carries no type (internal E399)
fn g(b: bool) -> i32 {
    const x: i32 = if b { 1 } else { 2 };
    return x;
}
