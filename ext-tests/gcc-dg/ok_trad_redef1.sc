// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/redef1.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; test only checks that redefining traditional macros with insignificant (whitespace-only) differences produces no redefinition warning. SafeC has no preprocessor, so every #define/#undef is dropped by hand; no code survives. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
