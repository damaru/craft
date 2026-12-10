// xfail: label statements are not typed yet (E399)
fn g(b: bool) -> void {
    outer: while b {
        while b {
            break outer;
        }
    }
}
