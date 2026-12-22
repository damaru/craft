// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020219-1.c
// tags: portable c89 needs-libc
// c-note: 1ULL << 63 is built as u64 shifted and cast to c_longlong; the
// c-note: shift count is the i32 mask as in C.
use libc = cinclude("stdlib.h");
fn foo() -> c_longlong {
    var C: c_longlong = ((1 as c_ulonglong) << 63) as c_longlong;
    var X: c_longlong = 0;
    var Y: i32 = 32;
    X = C >> (Y & 31);
    return X;
}
fn main() -> i32 {
    if (foo() != ((((1 as c_ulonglong) << 63) as c_longlong))) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
