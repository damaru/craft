// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/assert2.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; test only checks that malformed #assert directives and #if #predicate syntax raise errors. SafeC has no preprocessor and no #assert, so the malformed directives are dropped by hand (the errors they asserted cannot be expressed). main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
