// dump: hir
// q: Q202
// Typed HIR of a `splat` call: the receiver prints as a `copy` of the local
// and the callee as the `splat` member of `vec(f32, 4)`.
fn splat(a: vec(f32, 4), k: f32) -> vec(f32, 4) {
    return a.splat(k);
}
