// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020911-1.c
// tags: portable c89 needs-libc
// c-note: c is read-only and becomes const; the subtraction is done in
// c-note: i32 after C integer promotion of unsigned short.
use libc = cinclude("stdlib.h");
const c: c_ushort = 32768 as c_ushort;
fn main() -> i32 {
    var v: i32 = (c as i32) - 0x8000;
    if (v < 0 || v > 0x7fff) {
        libc.abort();
    }
    return 0;
}
