// q: Q202
// `load_unchecked`/`store_unchecked` are unsafe (§4.2), so the calls are
// written inside an unsafe block.
fn unchecked(a: vec(f32, 4), s: []f32, i: i32) -> vec(f32, 4) {
    var buf: [8]f32 = [..];
    unsafe {
        a.store_unchecked(^buf[0..4], i, a);
        return a.load_unchecked(s, i);
    }
}
