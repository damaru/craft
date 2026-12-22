// expect: E400 line 12 col 52
// expect: E400 line 15 col 25
// expect: E400 line 18 col 28
// q: Q59 Q115 Q202
// The same flag covers the other unsafe builtins of §12.3: get_unchecked,
// volatile_read and the unchecked vector load are E400 outside `unsafe`.
fn gu(a: [4]i32) -> i32 {
    var x: i32 = 0;
    unsafe { x = *get_unchecked(&a, 1); }
    return x;
}
fn gu_bad(a: [4]i32) -> i32 { return *get_unchecked(&a, 1); }
fn vol(a: [4]i32) -> i32 {
    const p: ptr i32 = raw_ptr(a);
    return volatile_read(p);
}
fn vec_load_bad(a: vec(f32, 4), s: []f32, i: i32) -> vec(f32, 4) {
    return a.load_unchecked(s, i);
}
