// source: refs/8cc/test/comp.c
// tags: portable c89 needs-libc needs-cpp
// c-note: test.h expect(a, b) macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. Float literals with an f
// c-note: suffix become as f32 casts; mixed float/double comparisons
// c-note: promote the float side with as f64, as C does.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn testmain() -> void {
    io.printf("Testing comparison operators ... ");;
    if (((1 < 2) as i32) != ((1) as i32)) { abort(); };
    if (((2 < 1) as i32) != ((0) as i32)) { abort(); };
    if (((1 == 1) as i32) != ((1) as i32)) { abort(); };
    if (((1 == 2) as i32) != ((0) as i32)) { abort(); };
    if (((1 != 1) as i32) != ((0) as i32)) { abort(); };
    if (((1 != 2) as i32) != ((1) as i32)) { abort(); };
    if (((1 <= 2) as i32) != ((1) as i32)) { abort(); };
    if (((2 <= 2) as i32) != ((1) as i32)) { abort(); };
    if (((2 <= 1) as i32) != ((0) as i32)) { abort(); };
    if (((1 >= 2) as i32) != ((0) as i32)) { abort(); };
    if (((2 >= 2) as i32) != ((1) as i32)) { abort(); };
    if (((2 >= 1) as i32) != ((1) as i32)) { abort(); };
    var i: i32 = 0 - 1;
    if (((i >= 0) as i32) != ((0) as i32)) { abort(); };
    if (((10.0 == 10.0) as i32) != ((1) as i32)) { abort(); };
    if (((10.0 == 20.0) as i32) != ((0) as i32)) { abort(); };
    if (((10.0 != 10.0) as i32) != ((0) as i32)) { abort(); };
    if (((10.0 != 20.0) as i32) != ((1) as i32)) { abort(); };
    if ((((10.0 as f32) == (10.0 as f32)) as i32) != ((1) as i32)) { abort(); };
    if ((((10.0 as f32) == (20.0 as f32)) as i32) != ((0) as i32)) { abort(); };
    if ((((10.0 as f32) != (10.0 as f32)) as i32) != ((0) as i32)) { abort(); };
    if ((((10.0 as f32) != (20.0 as f32)) as i32) != ((1) as i32)) { abort(); };
    if (((((10.0 as f32) as f64) == 10.0) as i32) != ((1) as i32)) { abort(); };
    if (((((10.0 as f32) as f64) == 20.0) as i32) != ((0) as i32)) { abort(); };
    if (((((10.0 as f32) as f64) != 10.0) as i32) != ((1) as i32)) { abort(); };
    if (((((10.0 as f32) as f64) != 20.0) as i32) != ((1) as i32)) { abort(); };
}
