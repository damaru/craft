// q: Q202
// Q202 §4.2: the unchecked vector load and store are accepted inside `unsafe`.
fn unchecked(a: vec(f32, 4), s: []f32, i: i32) -> vec(f32, 4) {
    var buf: [8]f32 = [..];
    unsafe {
        a.store_unchecked(^buf[0..4], i, a);
        return a.load_unchecked(s, i);
    }
}
