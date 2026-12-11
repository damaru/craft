// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/undef-opt-1.c
// tags: portable needs-cpp
// skip: dg-do preprocess test with -undef: the whole file is an #ifdef linux / #error guard. SafeC has no preprocessor or predefined macros, the guard is false under -undef, and no code remains to translate.
fn main() -> i32 {
    return 0;
}
