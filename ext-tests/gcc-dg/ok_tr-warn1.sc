// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/tr-warn1.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; test only checks -Wtraditional indentation warnings and #elif handling. SafeC has no preprocessor, so the directives are dropped by hand. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
