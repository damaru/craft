// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mi1.c
// tags: portable needs-cpp
// c-note: dg-do compile with -H; test that redundant includes are read once.
// c-note: The five guarded headers hand-expand to int a; int b; int c;
// c-note: int d; (each declared once despite repeated #includes), and
// c-note: mi1x.h only defines main->wibble under MIX_H, which is already
// c-note: defined in mi1.c, so it contributes nothing. File-scope ints
// c-note: become zero-initialized item-level vars.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
fn main() -> i32 {
    return a + b + c + d;
}
