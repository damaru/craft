// xfail: safec aborts with E399 before hir_verify; check_shuffle never types the index array literal
// q: Q202
// `shuffle` with one vector permutes its lanes by a constant index array.
fn shuf(a: vec(f32, 4)) -> vec(f32, 4) {
    return a.shuffle([0, 2, 1, 3]);
}
