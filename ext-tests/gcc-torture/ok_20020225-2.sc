// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020225-2.c
// tags: portable c89 needs-libc
// c-note: test is a SafeC keyword so the function is test_shift; union field writes and reads are inside unsafe.
use libc = cinclude("stdlib.h");
union U { i: i32, d: f64 }
fn test_shift(x: i32) -> i32 {
    var a: U = U { i: 0 };
    unsafe {
        a.d = 0.0;
        a.i = 1;
        return x >> a.i;
    }
}
fn main() -> i32 {
    if (test_shift(5) != 2) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
