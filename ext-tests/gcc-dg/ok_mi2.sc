// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mi2.c
// tags: portable needs-cpp
// c-note: dg-do compile; test for overly eager multiple-include optimization.
// c-note: mi2a.h includes mi2c.h without need_x (so x is not declared there,
// c-note: but t_h guard declares y); mi2b.h defines need_x then includes
// c-note: mi2c.h, whose #ifdef need_x branch now declares x. Hand-expanded
// c-note: result: extern int x; extern int y; as zero-initialized vars.
var x: i32 = 0;
var y: i32 = 0;
fn main() -> i32 {
    return x;
}
