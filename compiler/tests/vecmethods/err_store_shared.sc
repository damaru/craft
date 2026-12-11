// expect: E300 line 6 col 12
// q: Q202
// `store` needs an exclusive slice of the lane type; a shared `[]f32` is
// E300 at the call.
fn f(a: vec(f32, 4), s: []f32, i: i32) -> void {
    a.store(s, i, a);
}
