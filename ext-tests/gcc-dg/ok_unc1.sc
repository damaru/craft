// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/unc1.c
// tags: portable needs-cpp
// skip: dg-do preprocess test of an unterminated #if 1 (dg-error) whose kept content is only stray text tokens (blah blah blah / more text). SafeC has no preprocessor and no declarations or statements remain to translate.
fn main() -> i32 {
    return 0;
}
