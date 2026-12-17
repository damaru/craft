// source: refs/8cc/test/constexpr.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. File-scope pointer initialisers p1 = x1,
// c-note: q1 = x1 + 2 and p2 = &x2 + 1 have no item-level form in SafeC
// c-note: (borrowing a var global needs unsafe), so the pointers are
// c-note: file-scope vars initialised in testmain inside unsafe.
// c-note: p2[-1] is written as a stepped pointer dereference.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
var x1: [5]i32 = [1, 2, 3, 4, 5];
var p1: ptr i32 = null;
var q1: ptr i32 = null;
var x2: i32 = 7;
var p2: ptr i32 = null;
fn testmain() -> void {
    io.printf("Testing constexpr ... ");;
    unsafe {
        p1 = (&x1[0]) as ptr i32;
        q1 = ((&x1[0]) as ptr i32) + 2;
        p2 = ((&x2) as ptr i32) + 1;
    }
    var g: i32 = 0;
    unsafe {
        g = *p1;
    }
    if (((g) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        g = *q1;
    }
    if (((g) as i32) != ((3) as i32)) { abort(); };
    unsafe {
        var pp: ptr i32 = p2;
        pp = pp - 1;
        g = *pp;
    }
    if (((g) as i32) != ((7) as i32)) { abort(); };
}
