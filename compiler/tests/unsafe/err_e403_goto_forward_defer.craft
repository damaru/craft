// expect: E403 line 7 col 9
// q: Q86 Q79
// Spec §8.6: a forward `goto` may not skip a `defer` statement of the label's
// block.
fn f() -> void {
    unsafe {
        goto done;
        defer {
        }
    done:
        return;
    }
}
