// source: refs/chibicc/test/commonsym.c
// tags: portable c99 needs-libc needs-cpp
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Tentative and initialized
// c-note: definitions of the same global merge into one definition, as in
// c-note: C. common_ext2 is defined by the chibicc driver file common in
// c-note: the C harness; it is defined here with that value (3).
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
var x: i32 = 5;
var y: i32 = 7;
var common_ext1: i32 = 0;
var common_ext2: i32 = 3;
var common_local: i32 = 0;
fn main() -> i32 {
    chk(5, { var t: i32 = 0; unsafe { t = x; } t });
    chk(7, { var t: i32 = 0; unsafe { t = y; } t });
    chk(0, { var t: i32 = 0; unsafe { t = common_ext1; } t });
    chk(3, { var t: i32 = 0; unsafe { t = common_ext2; } t });
    var r: c_int = io.printf("OK\n");
    return 0;
}