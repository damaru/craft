// dump: hir
fn inc(x: i32) -> i32 { return x + 1; }
fn add(a: i32, b: i32) -> i32 { return a + b; }
fn g() -> i32 {
    const y: i32 = inc(add(1, 2));
    return inc(y);
}
