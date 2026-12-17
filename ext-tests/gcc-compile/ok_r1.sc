// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/r1.c
// tags: portable c89 needs-libc
// c-note: K&R/default-int parameters and implicit int returns are
// c-note: spelled i32 with a fall-off return 0; the assert argument
// c-note: is hoisted to a local. p3 passes a null ptr i32 to h3,
// c-note: as in the C (uninitialised int *p).
use sl = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn assert(a: i32) -> void {
    if (a != 1) {
        sl.abort();
    }
}
fn h1(p: ptr i32) -> i32 {
    unsafe {
        return (*p & 255);
    }
}
fn p1() -> i32 {
    var a: i32 = 0x01020304;
    var ok: i32 = (h1((&a) as ptr i32) == 0x04) as i32;
    assert(ok);
    return 0;
}
fn h2(a: i32) -> i32 {
    return (a > 0) as i32;
}
fn p2() -> i32 {
    assert(h2(1));
    return 0;
}
fn h3(p: ptr i32) -> i32 {
    unsafe {
        *p = *p | 255;
    }
    return 0;
}
fn p3() -> i32 {
    var p: ptr i32 = null;
    h3(p);
    return 0;
}
fn main() -> i32 {
    p1();
    p2();
    p3();
    io.puts("Compiler test passed.");
    return 0;
}
