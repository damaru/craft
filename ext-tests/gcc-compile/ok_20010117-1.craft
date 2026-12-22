// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010117-1.c
// tags: portable c89
// c-note: unsigned char globals are read/written inside unsafe; the
// c-note: arithmetic is widened to i32 as in C integer promotion.
var u: c_uchar = 0;
var v: c_uchar = 0;
var w: c_uchar = 0;
fn baz() -> void {
    unsafe {
        var d: i32 = 0;
        d = (u as i32) - (v as i32) - (w as i32);
        if ((d & 0x80) != 0) {
            v = 1 as c_uchar;
        }
    }
}