// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr71328.c
// tags: portable c89
// c-note: The label and goto are kept inside unsafe. The uninitialised
// c-note: e is zero-initialised, so e = e || d is sequenced through
// c-note: the zero start. d = d || a becomes d = 1 when a is nonzero.
// c-note: Global a, b and c are accessed inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
fn fn1() -> void {
    unsafe {
        var d: c_uchar = 3 as c_uchar;
        if (d > (11 as c_uchar)) {
            lbl_596: ;
            c = 0;
        }
        while (d == (0 as c_uchar)) {
            b = b;
        }
        var e: c_uchar = 0 as c_uchar;
        if ((e != (0 as c_uchar)) || (d != (0 as c_uchar))) {
            e = 1 as c_uchar;
        }
        d = e;
        if (a != 0) {
            d = 1 as c_uchar;
        }
        goto lbl_596;
    }
}
