// source: refs/8cc/test/decl.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. Pointer dereferences are sequenced through a
// c-note: temp inside unsafe. The unused function declarations t7, t8
// c-note: and t9 are dropped (SafeC has no bodiless declarations).
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn t1() -> void {
    var a: i32 = 1;
    if (((a + 2) as i32) != ((3) as i32)) { abort(); };
}
fn t2() -> void {
    var a: i32 = 1;
    var b: i32 = 48 + 2;
    var c: i32 = a + b;
    if (((c * 2) as i32) != ((102) as i32)) { abort(); };
}
fn t3() -> void {
    var a: [1]i32 = [55];
    var b: ptr i32 = (&a[0]) as ptr i32;
    var g: i32 = 0;
    unsafe {
        g = *b;
    }
    if (((g) as i32) != ((55) as i32)) { abort(); };
}
fn t4() -> void {
    var a: [2]i32 = [55, 67];
    var b: ptr i32 = (&a[0]) as ptr i32;
    var g: i32 = 0;
    unsafe {
        b = b + 1;
        g = *b;
    }
    if (((g) as i32) != ((67) as i32)) { abort(); };
}
fn t5() -> void {
    var a: [3]i32 = [20, 30, 40];
    var b: ptr i32 = (&a[0]) as ptr i32;
    var g: i32 = 0;
    unsafe {
        b = b + 1;
        g = *b;
    }
    if (((g) as i32) != ((30) as i32)) { abort(); };
}
fn t6() -> void {
    var a: [3]i32 = [20, 30, 40];
    if (((a[0]) as i32) != ((20) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing declaration ... ");;
    t1();
    t2();
    t3();
    t4();
    t5();
    t6();
}
