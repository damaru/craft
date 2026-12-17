// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020916-1.c
// tags: portable c89 needs-libc
// c-note: straight translation with explicit types.
use libc = cinclude("stdlib.h");
fn foo(a: i32) -> i32 {
    var x: i32 = 0;
    x = 0;
    if (a > 0) {
        x = 1;
    }
    if (a < 0) {
        x = 1;
    }
    return x;
}
fn main() -> i32 {
    if (foo(1) != 1) {
        libc.abort();
    }
    return 0;
}
