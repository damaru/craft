// dump: hir
// q: Q202
// Typed HIR of a `shuffle` call, once the index array is typed.  The golden
// cannot be generated on this tree: the verifier aborts first.
fn shuf(a: vec(f32, 4)) -> vec(f32, 4) {
    return a.shuffle([0, 2, 1, 3]);
}
