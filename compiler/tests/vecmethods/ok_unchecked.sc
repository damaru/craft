// q: Q202
// `load_unchecked`/`store_unchecked` type like their checked forms; M3 marks
// the call F2_NEEDS_UNSAFE for M5 and reports nothing here.
fn unchecked(a: vec(f32, 4), s: []f32, i: i32) -> vec(f32, 4) {
    var buf: [8]f32 = [..];
    a.store_unchecked(^buf[0..4], i, a);
    return a.load_unchecked(s, i);
}
