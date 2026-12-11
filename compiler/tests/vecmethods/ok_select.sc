// q: Q202
// `select` on a vector takes a mask and the alternative vector; on a mask it
// takes the two vectors it chooses between.
fn vec_select(a: vec(f32, 4), b: vec(f32, 4), m: mask(4)) -> vec(f32, 4) {
    return a.select(m, b);
}
fn mask_select(m: mask(4), a: vec(f32, 4), b: vec(f32, 4)) -> vec(f32, 4) {
    return m.select(a, b);
}
