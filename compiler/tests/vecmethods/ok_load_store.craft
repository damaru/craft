// q: Q202
// `load` reads a shared slice; `store` writes an exclusive slice, here the
// `slice_mut` that `^buf[lo..hi]` produces.
fn load(a: vec(f32, 4), s: []f32, i: i32) -> vec(f32, 4) {
    return a.load(s, i);
}
fn store(a: vec(f32, 4), i: i32) -> void {
    var buf: [8]f32 = [..];
    a.store(^buf[0..4], i, a);
}
