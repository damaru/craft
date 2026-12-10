// q: Q83
// xfail: block expressions in value position carry no type (internal E399)
fn g() -> i32 {
    const x: i32 = { 1 };
    return x;
}
