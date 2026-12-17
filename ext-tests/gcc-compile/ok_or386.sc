// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/or386.c
// tags: portable c89 needs-libc
// c-note: main is a K&R definition with no return statement;
// c-note: return 0 is added. printf comes from cinclude stdio.h.
use io = cinclude("stdio.h");
type xtype = i32;
fn foo(a: xtype) -> xtype {
    return a | 127;
}
fn main() -> i32 {
    io.printf("%08x\n", foo(-1));
    return 0;
}
