// source: refs/8cc/test/array.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. Array decay to int* is (&a[0]) as ptr i32 and
// c-note: dereferences are inside unsafe. The int x[][3] parameter of
// c-note: t6a is flattened to a ptr i32 with the row stride (3) written
// c-note: out. The int a[3*3] length is written as the literal 9.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn t1() -> void {
    var a: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
    var p: ptr i32 = (&a[0][0]) as ptr i32;
    var g: i32 = 0;
    unsafe {
        *p = 1;
        g = *p;
    }
    if (((g) as i32) != ((1) as i32)) { abort(); };
}
fn t2() -> void {
    var a: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
    var p: ptr i32 = (&a[0][0]) as ptr i32;
    var g: i32 = 0;
    unsafe {
        p = p + 1;
        *p = 1;
        *p = 32;
        g = *(p + 2);
    }
    if (((g) as i32) != ((32) as i32)) { abort(); };
}
fn t3() -> void {
    var a: [4][5]i32 = [[0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0], [0, 0, 0, 0, 0]];
    var p: ptr i32 = (&a[0][0]) as ptr i32;
    var g: i32 = 0;
    unsafe {
        var pp: ptr i32 = p + 5;
        pp = pp + 2;
        *pp = 62;
        g = *(p + 7);
    }
    if (((g) as i32) != ((62) as i32)) { abort(); };
}
fn t4() -> void {
    var a: [3]i32 = [1, 2, 3];
    if (((a[0]) as i32) != ((1) as i32)) { abort(); };
    if (((a[1]) as i32) != ((2) as i32)) { abort(); };
    if (((a[2]) as i32) != ((3) as i32)) { abort(); };
}
fn t5() -> void {
    var a: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
    a[0][1] = 1;
    a[1][1] = 2;
    var p: ptr i32 = (&a[0][0]) as ptr i32;
    var g1: i32 = 0;
    var g2: i32 = 0;
    unsafe {
        g1 = p[1];
        g2 = p[4];
    }
    if (((g1) as i32) != ((1) as i32)) { abort(); };
    if (((g2) as i32) != ((2) as i32)) { abort(); };
}
fn t6a(e: i32, x: ptr i32) -> void {
    var g: i32 = 0;
    unsafe {
        var pp: ptr i32 = x + 3;
        pp = pp + 1;
        g = *pp;
    }
    if (((g) as i32) != ((e) as i32)) { abort(); };
}
fn t6() -> void {
    var a: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
    var p: ptr i32 = (&a[0][0]) as ptr i32;
    unsafe {
        *(p + 4) = 65;
    }
    t6a(65, (&a[0][0]) as ptr i32);
}
fn t7() -> void {
    var a: [9]i32 = [0, 0, 0, 0, 0, 0, 0, 0, 0];
    a[8] = 68;
    if (((a[8]) as i32) != ((68) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing array ... ");;
    t1();
    t2();
    t3();
    t4();
    t5();
    t6();
    t7();
}
