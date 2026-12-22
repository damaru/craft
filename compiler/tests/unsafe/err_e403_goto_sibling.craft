// expect: E403 line 12 col 13
// q: Q86
// Spec §8.6: a `goto` may jump only to a label in the same block or an enclosing
// one; a sibling block's label is E403.
fn f() -> void {
    unsafe {
        {
        done:
            const z: i32 = 1;
        }
        {
            goto done;
        }
    }
}
