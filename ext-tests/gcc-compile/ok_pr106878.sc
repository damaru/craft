// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr106878.c
// tags: portable c89 needs-cpp
// c-note: __INTPTR_TYPE__/__UINTPTR_TYPE__ become c_long/c_ulong.
// c-note: 65535 << 16 is written as 65535 * 65536 in c_long (the
// c-note: literal is above the i32-first E313 limit, TI-06).
// c-note: Pointer-to-integer casts and address-of the global are
// c-note: inside unsafe.
var a: i32 = 0;
fn foo(c: ptr const i32) -> i32 {
    var mask: c_long = (65535 as c_long) * (65536 as c_long);
    var ap: ptr i32 = null;
    unsafe {
        ap = (&a) as ptr i32;
    }
    var dor: c_long = 0;
    var e: c_long = 0;
    unsafe {
        dor = (c as c_long) | (ap as c_long);
        e = c as c_long;
    }
    var d: c_ulong = (dor & mask) as c_ulong;
    var rhs: c_ulong = (e & mask) as c_ulong;
    if (d != rhs) {
        return 1;
    }
    return 0;
}
