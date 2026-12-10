// dump: hir
// q: Q149
fn fatal() diverges { trap("fatal"); }
fn g(b: bool) -> void {
    if b {
        trap("boom");
    }
    fatal();
    unreachable();
}
