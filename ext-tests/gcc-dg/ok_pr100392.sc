// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr100392.c
// tags: portable needs-cpp c99
// c-note: dg-do compile (-save-temps -fdirectives-only); the file is
// c-note: a single #include "pr100392.h" whose whole content is
// c-note: "int i = 1;" with no trailing newline, hand-resolved and
// c-note: written out directly. main added (compile-only file).
var i: c_int = 1;
fn main() -> i32 {
    return 0;
}
