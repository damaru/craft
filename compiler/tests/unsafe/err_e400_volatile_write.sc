// expect: E400 line 6 col 19
// q: Q59 Q115
// Spec §12.3: `volatile_write` is an unsafe builtin and is E400 outside `unsafe`.
fn f(a: [4]i32) -> void {
    const p: ptr i32 = raw_ptr(a);
    volatile_write(p, 1);
}
