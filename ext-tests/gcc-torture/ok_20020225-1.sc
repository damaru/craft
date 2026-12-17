// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020225-1.c
// tags: portable c89 needs-libc
// c-note: 0x80000001 is built from a shifted c_uint because it exceeds the
// c-note: signed literal range; the mask is converted to c_ulong like C.
use libc = cinclude("stdlib.h");
fn foo(base: c_ulong, val: c_uint) -> c_ulong {
    var m: c_uint = ((1 as c_uint) << 31) | (1 as c_uint);
    return base + ((val & m) as c_ulong);
}
fn main() -> i32 {
    if (foo(0 as c_ulong, 0x0ffffff0 as c_uint) != 0 as c_ulong) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
