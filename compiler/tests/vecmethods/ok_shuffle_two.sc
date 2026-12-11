// xfail: safec aborts with E399 before hir_verify; check_shuffle never types the index array literal
// q: Q202
// With two vectors the indices address 2*N lanes: the first vector's lanes,
// then the second's.
fn shuf(a: vec(f32, 4), b: vec(f32, 4)) -> vec(f32, 4) {
    return a.shuffle(b, [0, 5, 2, 7]);
}
