// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010117-2.c
// tags: portable c89
// c-note: unsigned char globals a/b are snapshotted to i32 locals inside
// c-note: unsafe (C integer promotion made explicit) and written back
// c-note: there; b updates accumulate in the local snapshot.
var a: c_uchar = 0;
var b: c_uchar = 0;
fn baz() -> void {
    var has: bool = false;
    unsafe {
        has = ((b & (0x08 as c_uchar)) != (0 as c_uchar));
    }
    if (has) {
        unsafe {
            var av: i32 = a as i32;
            var bv: i32 = b as i32;
            var g: i32 = 0;
            var c1: i32 = bv & 0x01;
            var d: i32 = av - g - c1;
            var e: i32 = (av & 0x0f) - (g & 0x0f);
            var f1: i32 = (av & 0xf0) - (g & 0xf0);
            var h: i32 = (av & 0x0f) - (g & 0x0f);
            if ((((av ^ g) & (av ^ d)) & 0x80) != 0) {
                bv = bv | 0x40;
            }
            if ((d & 0xff00) == 0) {
                bv = bv | 0x01;
            }
            if (((av - h - c1) & 0xff) == 0) {
                bv = bv | 0x02;
            }
            if (((av - g - c1) & 0x80) != 0) {
                bv = bv | 0x80;
            }
            b = bv as c_uchar;
            a = ((e & 0x0f) | (f1 & 0xf0)) as c_uchar;
        }
    }
}