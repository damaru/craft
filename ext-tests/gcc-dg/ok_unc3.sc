// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/unc3.c
// tags: portable needs-cpp
// skip: dg-do preprocess test of an unterminated #if 1 / #else (-:#else dg-error) with no content at all. SafeC has no preprocessor and nothing remains to translate.
fn main() -> i32 {
    return 0;
}
