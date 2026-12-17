// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020904-1.c
// tags: portable c89 needs-libc
// c-note: u8 is c_uchar; the division promotes both operands to i32 as C.
use libc = cinclude("stdlib.h");
fn fun(y: c_uchar) -> c_uchar {
    var x: c_uchar = (((255 as c_uchar) as i32) / (y as i32)) as c_uchar;
    return x;
}
fn main() -> i32 {
    if (fun(2 as c_uchar) != (127 as c_uchar)) {
        libc.abort();
    }
    return 0;
}
