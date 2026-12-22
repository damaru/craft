// source: refs/8cc/test/conversion.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect/expectf macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. _Bool assignments from
// c-note: nonzero values become != 0, and double-to-float conversion
// c-note: is an explicit as f32.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn test_bool() -> void {
    var v: bool = false;
    v = 3 != 0;
    if (((v) as i32) != ((1) as i32)) { abort(); };
    v = 5 != 0;
    if (((v) as i32) != ((1) as i32)) { abort(); };
    v = 0.5 != 0.0;
    if (((v) as i32) != ((1) as i32)) { abort(); };
    v = 0.0 != 0.0;
    if (((v) as i32) != ((0) as i32)) { abort(); };
}
fn test_float() -> void {
    var a: f64 = 4.0;
    var b: f32 = a as f32;
    if (((b) as f32) != ((4.0) as f32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing type conversion ... ");;
    test_bool();
    test_float();
}
