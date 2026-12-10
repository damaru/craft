// dump: hir
// q: Q202
// vec(f32, 8), vec(i32, 4) and mask(4) as field, parameter, result and
// local types, printed in the canonical constructor form.
struct V {
    f: vec(f32, 8),
    i: vec(i32, 4),
    m: mask(4),
}
fn types(f: vec(f32, 8), i: vec(i32, 4), m: mask(4)) -> mask(4) {
    const x: vec(f32, 8) = f;
    const y: vec(i32, 4) = i;
    const z: mask(4) = m;
    return z;
}
