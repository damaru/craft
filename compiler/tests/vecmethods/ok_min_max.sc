// q: Q202
// `min`/`max` take another vector or one lane scalar and give back the
// receiver's vector.
fn extrema(a: vec(f32, 4), b: vec(f32, 4), k: f32) -> vec(f32, 4) {
    return a.min(b).max(k);
}
