// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20120830-2.c
// tags: portable c89
// c-note: *dirProps is read into a local inside unsafe; the shifted
// c-note: 1UL test is then plain integer arithmetic.
fn ubidi_writeReordered_49(dest: ptr i32, dirProps: ptr const c_uchar) -> void {
    var dv: c_uchar = 0;
    unsafe {
        dv = *dirProps;
    }
    var bit: c_ulong = (1 as c_ulong) << (dv as c_ulong);
    if ((bit & (1 as c_ulong)) == (0 as c_ulong)) {
        unsafe {
            *dest = 1;
        }
    }
}
