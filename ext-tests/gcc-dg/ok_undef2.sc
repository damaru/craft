// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/undef2.c
// tags: portable needs-cpp c99
// skip: dg-do preprocess test whose whole content is #undef directives for the predefined macros __DATE__/__TIME__/__FILE__/__LINE__/__STDC__ (each a dg-warning). SafeC has no preprocessor or predefined macros, and no code remains to translate.
fn main() -> i32 {
    return 0;
}
