// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020328-1.c
// tags: portable c89 needs-libc
// c-note: 0xfffffffc is written as ~3; reading the var global b is unsafe.
use libc = cinclude("stdlib.h");
var b: i32 = 0;
fn func() -> void {
}
fn testit(x: i32) -> void {
    if (x != 20) {
        libc.abort();
    }
}
fn main() -> i32 {
    var a: i32 = 0;
    unsafe {
        if (b != 0) {
            func();
        }
    }
    var v: i32 = (a + 23) & (~3);
    testit(v);
    libc.exit(0);
    return 0;
}
