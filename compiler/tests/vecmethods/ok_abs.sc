// q: Q202
// `abs` clears the sign bit of a float lane and takes the magnitude of an
// integer lane.
fn abs_v(a: vec(f32, 4), b: vec(i32, 4)) -> vec(f32, 4) {
    const i: vec(i32, 4) = b.abs();
    return a.abs();
}
