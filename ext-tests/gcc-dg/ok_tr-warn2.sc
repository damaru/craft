// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/tr-warn2.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; test only checks -Wtraditional warnings for function-like macros used without arguments. SafeC has no preprocessor, so the macros and probes are dropped by hand. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
