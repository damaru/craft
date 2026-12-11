// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/mi2.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; test only checks that the multiple-include optimization is not over-eager. Hand-expanded: mi2a.h includes mi2c.h with need_x undefined (no x), then mi2b.h defines need_x and re-includes mi2c.h, which declares extern int x under #ifndef have_x and extern int y under #ifndef t_h. The declarations are file-scope vars; main returns x.
var x: i32 = 0;
var y: i32 = 0;
fn main() -> i32 {
    return x;
}
