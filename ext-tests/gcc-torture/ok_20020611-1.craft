// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020611-1.c
// tags: portable c89 needs-libc
// c-note: the duplicate tentative definition of n is one var; global
// c-note: p/k/n accesses are inside unsafe and h is c_uint as in C.
use libc = cinclude("stdlib.h");
var p: i32 = 0;
var k: i32 = 0;
var n: c_uint = 30;
fn x() -> void {
    var h: c_uint = 0;
    unsafe {
        if (n <= (30 as c_uint)) {
            h = 1 as c_uint;
        } else {
            h = 0 as c_uint;
        }
        if (h != 0 as c_uint) {
            p = 1;
        } else {
            p = 0;
        }
        if (h != 0 as c_uint) {
            k = 1;
        } else {
            k = 0;
        }
    }
}
fn main() -> i32 {
    x();
    unsafe {
        if (p != 1 || k != 1) {
            libc.abort();
        }
    }
    libc.exit(0);
    return 0;
}
