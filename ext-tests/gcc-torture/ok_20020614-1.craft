// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020614-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: SCHAR_MAX is 127 and UCHAR_MAX is 255; casts to c_schar and
// c_uchar wrap as C requires and division promotes to i32.
use libc = cinclude("stdlib.h");
fn main() -> i32 {
    var i: i32 = 0;
    var j: c_schar = 0;
    var k: c_uchar = 0;
    i = 127;
    j = ((((i << 1) as c_schar) as i32) / 2) as c_schar;
    if (j != (0 - 1) as c_schar) {
        libc.abort();
    }
    j = ((((i * 2) as c_schar) as i32) / 2) as c_schar;
    if (j != (0 - 1) as c_schar) {
        libc.abort();
    }
    i = 255;
    k = ((((i << 1) as c_uchar) as i32) / 2) as c_uchar;
    if (k != (127 as c_uchar)) {
        libc.abort();
    }
    k = ((((i * 2) as c_uchar) as i32) / 2) as c_uchar;
    if (k != (127 as c_uchar)) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
