// q: Q133 Q149
fn f() -> i32 {
    const x: i32 = trap("boom");
    return x;
}
fn g() -> void {
    unreachable();
}
