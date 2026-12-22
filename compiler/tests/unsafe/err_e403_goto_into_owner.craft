// expect: E403 line 6 col 9
// q: Q86
// Spec §8.6: a forward `goto` may not jump into the scope of an owned declaration.
fn f() -> void {
    unsafe {
        goto done;
        var x: own(i32) = box(1);
    done:
        return;
    }
}
