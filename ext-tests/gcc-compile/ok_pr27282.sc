// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr27282.c
// tags: portable c89
// c-note: the 3/3/1-bit fields are widened to plain c_uint
// c-note: fields; only equality of margin_a/visible is tested,
// c-note: so the bit widths and layout are not observed.
struct ColRowInfo {
    size_pts: f32,
    margin_a: c_uint,
    margin_b: c_uint,
    visible: c_uint
}
struct GnmSheetRange {
}
fn colrow_equal(a: ptr ColRowInfo, b: ptr ColRowInfo) -> i32 {
    var eq: bool = false;
    unsafe {
        eq = (((*a).size_pts == (*b).size_pts) && ((*a).margin_a == (*b).margin_a)) && ((*a).visible == (*b).visible);
    }
    if (eq) {
        return 1;
    }
    return 0;
}
