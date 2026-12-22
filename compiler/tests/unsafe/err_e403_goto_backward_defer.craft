// expect: E403 line 10 col 9
// q: Q86 Q79
// Spec §8.6: a backward `goto` may not jump over a `defer` statement of the block
// that holds the label.
fn f() -> void {
    unsafe {
    done:
        defer {
        }
        goto done;
    }
}
