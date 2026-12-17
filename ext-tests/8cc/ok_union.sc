// source: refs/8cc/test/union.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. Anonymous unions are named Un1/Un2/UnSz1..3 at
// c-note: item level; _Alignas(8) on a member becomes a pragma(align(8))
// c-note: c_char alias. Union reads are sequenced inside unsafe; the
// c-note: implicit-int return type of test_sizeof is dropped.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
pragma(align(8)) type Al8Char = c_char;
union Un1 { a: i32, b: i32 }
union Un2 { a: [4]c_char, b: i32 }
union UnSz1 { a: c_char, b: i32 }
union UnSz2 { a: f64, b: i32 }
union UnSz3 { a: Al8Char, b: i32 }
fn t1() -> void {
    var x: Un1 = Un1 { a: 0 };
    x.a = 90;
    var g: i32 = 0;
    unsafe {
        g = x.b;
    }
    if (((g) as i32) != ((90) as i32)) { abort(); };
}
fn t2() -> void {
    var x: Un2 = Un2 { b: 0 };
    x.b = 0;
    x.a[1] = 1 as c_char;
    var g: i32 = 0;
    unsafe {
        g = x.b;
    }
    if (((g) as i32) != ((256) as i32)) { abort(); };
}
fn t3() -> void {
    var x: Un2 = Un2 { b: 0 };
    x.a[0] = 0 as c_char;
    x.a[1] = 0 as c_char;
    x.a[2] = 0 as c_char;
    x.a[3] = 0 as c_char;
    x.a[1] = 1 as c_char;
    var g: i32 = 0;
    unsafe {
        g = x.b;
    }
    if (((g) as i32) != ((256) as i32)) { abort(); };
}
fn test_sizeof() -> void {
    if (((sizeof(UnSz1)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(UnSz2)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(UnSz3)) as usize) != ((8) as usize)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing union ... ");;
    t1();
    t2();
    t3();
    test_sizeof();
}
