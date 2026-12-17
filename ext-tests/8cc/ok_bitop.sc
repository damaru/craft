// source: refs/8cc/test/bitop.c
// tags: portable c89 needs-libc needs-cpp
// c-note: test.h expect(a, b) macros are expanded by hand below to
// c-note: abort-on-mismatch comparisons; print("...") from the test.h
// c-note: driver is written as the printf of the same Testing text.
// c-note: ((unsigned)-1) is written as (0 as c_uint) - 1 to avoid a
// c-note: literal-to-signed conversion.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn test_or() -> void {
    if (((1 | 2) as i32) != ((3) as i32)) { abort(); };
    if (((2 | 5) as i32) != ((7) as i32)) { abort(); };
    if (((2 | 7) as i32) != ((7) as i32)) { abort(); };
}
fn test_and() -> void {
    if (((1 & 2) as i32) != ((0) as i32)) { abort(); };
    if (((2 & 7) as i32) != ((2) as i32)) { abort(); };
}
fn test_not() -> void {
    if (((~0) as i32) != ((0 - 1) as i32)) { abort(); };
    if (((~2) as i32) != ((0 - 3) as i32)) { abort(); };
    if (((~0 - 1) as i32) != ((0) as i32)) { abort(); };
}
fn test_xor() -> void {
    if (((15 ^ 5) as i32) != ((10) as i32)) { abort(); };
}
fn test_shift() -> void {
    if (((1 << 4) as i32) != ((16) as i32)) { abort(); };
    if (((3 << 4) as i32) != ((48) as i32)) { abort(); };
    if (((15 >> 3) as i32) != ((1) as i32)) { abort(); };
    if (((8 >> 2) as i32) != ((2) as i32)) { abort(); };
    if ((((((0 as c_uint) - (1 as c_uint)) >> (31 as c_uint))) as i32) != ((1) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing bitwise operators ... ");;
    test_or();
    test_and();
    test_not();
    test_xor();
    test_shift();
}
