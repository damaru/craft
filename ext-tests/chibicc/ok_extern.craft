// source: refs/chibicc/test/extern.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. The extern objects and
// c-note: functions are defined by the chibicc driver file common in the C
// c-note: harness; they are defined here with those values. inline is
// c-note: dropped. Local extern declarations are dropped (definitions are
// c-note: visible at file scope). Global reads are inside unsafe.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
var ext1: i32 = 5;
var ext2: ptr i32 = null;
var ext3: i32 = 7;
fn inline_fn() -> i32 {
    return 3;
}
fn ext_fn1(x: i32) -> i32 {
    return x;
}
fn ext_fn2(x: i32) -> i32 {
    return x;
}
fn main() -> i32 {
    unsafe {
        ext2 = (&ext1) as ptr i32;
    }
    chk(5, { var t: i32 = 0; unsafe { t = ext1; } t });
    chk(5, { var t: i32 = 0; unsafe { t = *ext2; } t });
    chk(7, { var t: i32 = 0; unsafe { t = ext3; } t });
    chk(5, ext_fn1(5));
    chk(8, ext_fn2(8));
    var r: c_int = io.printf("OK\n");
    return 0;
}