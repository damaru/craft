// expect: E403 line 9 col 9
// q: Q86
// Spec §8.6: a backward `goto` may not jump over an owner declaration of the
// block that holds the label.
fn f() -> void {
    unsafe {
    done:
        var x: own(i32) = box(1);
        goto done;
    }
}
