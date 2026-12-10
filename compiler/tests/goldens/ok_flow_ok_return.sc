// dump: hir
fn early(b: bool) -> i32 {
    if b {
        return 1;
    }
    return 2;
}
fn g() -> i32 {
    return early(false);
}
