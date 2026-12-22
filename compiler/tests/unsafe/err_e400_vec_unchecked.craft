// expect: E400 line 7 col 28
// expect: E400 line 11 col 22
// q: Q202
// Q202 §4.2: `load_unchecked` and `store_unchecked` are unsafe operations and
// are E400 outside an `unsafe` block.
fn load_bad(a: vec(f32, 4), s: []f32, i: i32) -> vec(f32, 4) {
    return a.load_unchecked(s, i);
}

fn store_bad(a: vec(f32, 4), dst: mut([4]f32), i: i32) -> void {
    a.store_unchecked(dst[0..4], i, a);
}
