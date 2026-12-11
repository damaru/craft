// expect: E331 line 3 col 12
// xfail: safec aborts with E399 before it reports E331; check_shuffle leaves the index array literal untyped
// q: Q202
// An index above the lane count is E331 at the call.
fn f(a: vec(f32, 4)) -> vec(f32, 4) {
    return a.shuffle([0, 1, 2, 9]);
}
