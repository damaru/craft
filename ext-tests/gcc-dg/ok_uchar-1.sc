// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/uchar-1.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess with -funsigned-char -fsigned-char; test only checks that __CHAR_UNSIGNED__ is not defined when both -funsigned-char and -fsigned-char are given (the last wins). SafeC has no preprocessor, so the #if/#error is resolved by hand: the branch is not taken and no code survives. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
