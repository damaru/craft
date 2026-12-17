// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/andmem.c
// tags: portable c89 needs-libc
// c-note: K&R definitions normalized; the complements fold to signed
// c-note: masks (~0xff=-256, ~0xff00=-65280, ~0xffff0000=65535,
// c-note: ~0xffff=-65536 on 32-bit i32). Deref updates are in unsafe.
// c-note: printf via cinclude stdio.h.
use io = cinclude("stdio.h");
fn p1(p: ptr i32) -> void {
    unsafe {
        *p = (*p) & (-256);
    }
}
fn p2(p: ptr i32) -> void {
    unsafe {
        *p = (*p) & (-65280);
    }
}
fn p3(p: ptr i32) -> void {
    unsafe {
        *p = (*p) & 65535;
    }
}
fn p4(p: ptr i32) -> void {
    unsafe {
        *p = (*p) & (-65536);
    }
}
fn main() -> i32 {
    var a: i32 = 0;
    a = 305419896;
    p1((&a) as ptr i32);
    io.printf("%x\n", a as c_int);
    a = 305419896;
    p2((&a) as ptr i32);
    io.printf("%x\n", a as c_int);
    a = 305419896;
    p3((&a) as ptr i32);
    io.printf("%x\n", a as c_int);
    a = 305419896;
    p4((&a) as ptr i32);
    io.printf("%x\n", a as c_int);
    return 0;
}
