// dump: hir
fn g(b: bool) -> void {
    outer: while b {
        while b {
            break outer;
        }
    }
}
