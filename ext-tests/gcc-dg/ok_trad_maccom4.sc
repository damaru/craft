// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/maccom4.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess with -CC -traditional-cpp; test only checks that a comment in a macro definition is saved and copied to the output on expansion. SafeC has no preprocessor and comments are not output, so the macro and its expansion (def, expanding to nothing but the comment) are dropped by hand; main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
