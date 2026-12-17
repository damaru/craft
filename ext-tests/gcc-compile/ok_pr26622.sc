// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr26622.c
// tags: portable c89
// c-note: the var global g is read inside unsafe. The boolean
// c-note: ((g & 0x80) != 0) is sequenced to an i32, widened to
// c_longlong, shifted, and returned as c_ulonglong.
var g: c_uchar = 0;
fn foo() -> c_ulonglong {
    var gv: c_uchar = 0;
    unsafe {
        gv = g;
    }
    var b: i32 = 0;
    if ((gv & (128 as c_uchar)) != (0 as c_uchar)) {
        b = 1;
    }
    var lv: c_longlong = b as c_longlong;
    return (lv << (7 as c_longlong)) as c_ulonglong;
}
