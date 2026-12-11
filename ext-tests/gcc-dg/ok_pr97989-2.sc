// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr97989-2.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess -g2 -g3 -P; #define foo bar only feeds -E -dD macro output scanning, so int i is written out directly. main added (compile-only file).
var i: c_int = 0;
fn main() -> i32 {
    return 0;
}
