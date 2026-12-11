// dump: hir
// xfail: safec aborts with E399 before emitting any HIR, so no stable golden can be produced; check_shuffle leaves the index array literal untyped
// q: Q202
// Typed HIR of a `shuffle` call, once the index array is typed.  The golden
// cannot be generated on this tree: the verifier aborts first.
fn shuf(a: vec(f32, 4)) -> vec(f32, 4) {
    return a.shuffle([0, 2, 1, 3]);
}
