// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/pr69869.c
// tags: portable needs-cpp c99
// skip: dg-do preprocess -traditional-cpp error test (unterminated comment from a/**/b expansion); no translatable SafeC code remains
fn main() -> i32 {
    return 0;
}
