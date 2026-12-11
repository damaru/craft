// expect: E331 line 5 col 21
// q: Q202
// An index above the lane count is E331 at the call.
fn f(a: vec(f32, 4)) -> vec(f32, 4) {
    return a.shuffle([0, 1, 2, 9]);
}
