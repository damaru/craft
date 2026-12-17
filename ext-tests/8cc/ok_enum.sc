// source: refs/8cc/test/enum.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. Anonymous enums are named at item level (EGlob,
// c-note: EX, EY); enum members are written qualified (EGlob.g1), as
// c-note: SafeC does not import enumerators unqualified.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
enum EGlob { g1, g2, g3 }
enum EX { x }
enum EY { y }
enum ETag { z }
var global1: EGlob = EGlob.g1;
fn testmain() -> void {
    io.printf("Testing enum ... ");;
    if (((EGlob.g1 as i32) as i32) != ((0) as i32)) { abort(); };
    if (((EGlob.g3 as i32) as i32) != ((2) as i32)) { abort(); };
    var v: EX = EX.x;
    if (((EX.x as i32) as i32) != ((0) as i32)) { abort(); };
    if (((EY.y as i32) as i32) != ((0) as i32)) { abort(); };
    var a: ETag = ETag.z;
    if (((ETag.z as i32) as i32) != ((0) as i32)) { abort(); };
    if (((a as i32) as i32) != ((0) as i32)) { abort(); };
}
