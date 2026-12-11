// q: Q202
// `splat` broadcasts one lane value across a float or an integer vector.
fn splat_f(a: vec(f32, 4), k: f32) -> vec(f32, 4) { return a.splat(k); }
fn splat_i(a: vec(i32, 8), k: i32) -> vec(i32, 8) { return a.splat(k); }
