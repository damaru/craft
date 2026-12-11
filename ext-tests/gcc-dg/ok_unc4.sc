// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/unc4.c
// tags: portable needs-cpp
// skip: dg-do preprocess test of unbalanced-conditional diagnostics (#endif/#else/#elif without #if) whose terminated #if blocks contain only stray tokens (blah/ignored) and #includes of unc1.c. SafeC has no preprocessor and no declarations or statements remain to translate.
fn main() -> i32 {
    return 0;
}
