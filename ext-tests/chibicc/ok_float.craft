// source: refs/chibicc/test/float.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. int operands of float
// c-note: conversions and comparisons get explicit as casts; float-valued
// c-note: actuals are cast to i32, mirroring the C assert(int, int)
// c-note: conversion. f-suffixed literals become f32 values widened to
// c-note: f64 where C compares them with doubles. !x on floats becomes
// c-note: !(x != 0.0). Ternary float conditions become != 0.0 tests.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn main() -> i32 {
    chk(35, (((35 as c_char) as f32)) as i32);
    chk(35, (((35 as c_short) as f32)) as i32);
    chk(35, (((35 as i32) as f32)) as i32);
    chk(35, (((35 as c_long) as f32)) as i32);
    chk(35, (((35 as c_uchar) as f32)) as i32);
    chk(35, (((35 as c_ushort) as f32)) as i32);
    chk(35, (((35 as c_uint) as f32)) as i32);
    chk(35, (((35 as c_ulong) as f32)) as i32);
    chk(35, (((35 as c_char) as f64)) as i32);
    chk(35, (((35 as c_short) as f64)) as i32);
    chk(35, (((35 as i32) as f64)) as i32);
    chk(35, (((35 as c_long) as f64)) as i32);
    chk(35, (((35 as c_uchar) as f64)) as i32);
    chk(35, (((35 as c_ushort) as f64)) as i32);
    chk(35, (((35 as c_uint) as f64)) as i32);
    chk(35, (((35 as c_ulong) as f64)) as i32);
    chk(35, (((35 as f32)) as c_char) as i32);
    chk(35, (((35 as f32)) as c_short) as i32);
    chk(35, (((35 as f32)) as i32) as i32);
    chk(35, (((35 as f32)) as c_long) as i32);
    chk(35, (((35 as f32)) as c_uchar) as i32);
    chk(35, (((35 as f32)) as c_ushort) as i32);
    chk(35, (((35 as f32)) as c_uint) as i32);
    chk(35, (((35 as f32)) as c_ulong) as i32);
    chk(35, (((35 as f64)) as c_char) as i32);
    chk(35, (((35 as f64)) as c_short) as i32);
    chk(35, (((35 as f64)) as i32) as i32);
    chk(35, (((35 as f64)) as c_long) as i32);
    chk(35, (((35 as f64)) as c_uchar) as i32);
    chk(35, (((35 as f64)) as c_ushort) as i32);
    chk(35, (((35 as f64)) as c_uint) as i32);
    chk(35, (((35 as f64)) as c_ulong) as i32);
    chk(0 - 2147483647 - 1, ((((0 - 1) as c_long) as c_ulong) as f64) as i32);
    chk(1, ((2e3) == (2e3)) as i32);
    chk(0, ((2e3) == (2e5)) as i32);
    chk(1, ((2.0) == (2 as f64)) as i32);
    chk(0, ((5.1) < (5 as f64)) as i32);
    chk(0, ((5.0) < (5 as f64)) as i32);
    chk(1, ((4.9) < (5 as f64)) as i32);
    chk(0, ((5.1) <= (5 as f64)) as i32);
    chk(1, ((5.0) <= (5 as f64)) as i32);
    chk(1, ((4.9) <= (5 as f64)) as i32);
    chk(1, (((2e3 as f32) as f64) == (2e3)) as i32);
    chk(0, (((2e3 as f32) as f64) == (2e5)) as i32);
    chk(1, (((2.0 as f32) as f64) == (2 as f64)) as i32);
    chk(0, (((5.1 as f32) as f64) < (5 as f64)) as i32);
    chk(0, (((5.0 as f32) as f64) < (5 as f64)) as i32);
    chk(1, (((4.9 as f32) as f64) < (5 as f64)) as i32);
    chk(0, (((5.1 as f32) as f64) <= (5 as f64)) as i32);
    chk(1, (((5.0 as f32) as f64) <= (5 as f64)) as i32);
    chk(1, (((4.9 as f32) as f64) <= (5 as f64)) as i32);
    chk(6, ((2.3) + (3.8)) as i32);
    chk(0 - 1, ((2.3) - (3.8)) as i32);
    chk(0 - 3, ((0.0) - (3.8)) as i32);
    chk(13, ((3.3) * (4 as f64)) as i32);
    chk(2, ((5.0) / (2 as f64)) as i32);
    chk(6, (((2.3 as f32) as f64) + ((3.8 as f32) as f64)) as i32);
    chk(6, (((2.3 as f32) as f64) + (3.8)) as i32);
    chk(0 - 1, (((2.3 as f32) as f64) - (3.8)) as i32);
    chk(0 - 3, ((0.0) - ((3.8 as f32) as f64)) as i32);
    chk(13, (((3.3 as f32) as f64) * (4 as f64)) as i32);
    chk(2, (((5.0 as f32) as f64) / (2 as f64)) as i32);
    chk(0, (((0.0) / (0.0)) == ((0.0) / (0.0))) as i32);
    chk(1, (((0.0) / (0.0)) != ((0.0) / (0.0))) as i32);
    chk(0, (((0.0) / (0.0)) < (0 as f64)) as i32);
    chk(0, (((0.0) / (0.0)) <= (0 as f64)) as i32);
    chk(0, (((0.0) / (0.0)) > (0 as f64)) as i32);
    chk(0, (((0.0) / (0.0)) >= (0 as f64)) as i32);
    chk(0, (!((3.0) != 0.0)) as i32);
    chk(1, (!((0.0) != 0.0)) as i32);
    chk(0, (!(((3.0 as f32) as f64) != 0.0)) as i32);
    chk(1, (!(((0.0 as f32) as f64) != 0.0)) as i32);
    chk(5, if (0.0 != 0.0) { 3 } else { 5 });
    chk(3, if (1.2 != 0.0) { 3 } else { 5 });
    var r: c_int = io.printf("OK\n");
    return 0;
}