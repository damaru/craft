// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/andm.c
// tags: portable c89 needs-libc
// c-note: K&R definitions normalized; 0xfff00000 folds to the signed
// c-note: i32 mask -1048576 (same bits). printf via cinclude stdio.h.
use io = cinclude("stdio.h");
fn foo(p: ptr i32) -> i32 {
    var v: i32 = 0;
    unsafe {
        v = *p;
    }
    var eq: bool = (v & 255) == 0;
    return eq as i32;
}
fn bar(a: i32) -> i32 {
    var eq: bool = (a & (-1048576)) == 0;
    return eq as i32;
}
fn main() -> i32 {
    io.printf("%d%d\n", bar(-1) as c_int, bar(0) as c_int);
    return 0;
}
