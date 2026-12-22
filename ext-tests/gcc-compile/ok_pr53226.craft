// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53226.c
// tags: portable c89
// c-note: y and z are promoted to i32 for the loop bounds; the
// c-note: shift count is spelled in c_ulonglong (TI-55) and the
// c-note: store through x is inside unsafe.
fn foo(x: ptr c_ulong, y: c_char, z: c_char) -> void {
    var i: i32 = y as i32;
    var zi: i32 = z as i32;
    while (i < zi) {
        var av: c_ulong = ((i as c_uchar) as c_ulong) & (63 as c_ulong);
        var bv: c_ulonglong = (1 as c_ulonglong) << (av as c_ulonglong);
        unsafe {
            *x = *x | (bv as c_ulong);
        }
        i += 1;
    }
}
