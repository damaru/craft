// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dshift.c
// tags: portable c89 needs-libc
// c-note: dg -std=gnu89 dropped. K&R definition normalized. The
// c-note: two large hex constants are composed from 16-bit chunks
// c-note: (a literal above 65535 is rejected in a c_uint context,
// c-note: E313). printf comes from cinclude stdio.h; main falls
// c-note: off the end in C, so a return 0 is added.

use io = cinclude("stdio.h");
fn foo(b: c_uint, c: c_uint) -> c_uint {
    return ((b << 12) | (c >> 20));
}
fn main() -> i32 {
    var x: c_uint = ((0x1122 as c_uint) << 16) | (0x3344 as c_uint);
    var y: c_uint = ((0xaabb as c_uint) << 16) | (0xccdd as c_uint);
    io.printf("0x%x\n", foo(x, y));
    return 0;
}
