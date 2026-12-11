// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/redef2.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; test only checks that redefining traditional macros with significant differences produces a redefinition warning. SafeC has no preprocessor, so every #define/#undef is dropped by hand; no code survives. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
