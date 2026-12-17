// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020805-1.c
// tags: portable c89 needs-libc
// c-note: n is read-only and becomes const; the unsigned arithmetic uses
// c-note: explicit c_uint conversions.
use libc = cinclude("stdlib.h");
const n: c_uint = 1;
fn check(m: c_uint) -> void {
    if (m != ((0 - 1) as c_uint)) {
        libc.abort();
    }
}
fn main() -> i32 {
    var m: c_uint = 0;
    m = ((1 as c_uint) | ((2 as c_uint) - n)) | ((0 as c_uint) - n);
    check(m);
    libc.exit(0);
    return 0;
}
