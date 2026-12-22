// expect: E400 line 5 col 14
// q: Q83
// Spec §12.3: converting a raw pointer to a borrow or owner is an unsafe operation.
fn f(p: ptr i32) -> own(i32) {
    return p as own(i32);
}
