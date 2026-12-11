// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/maccom2.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess with -CC -traditional-cpp; test only checks that a comment between #define and the macro name is treated as whitespace, so def expands to passed. SafeC has no preprocessor, so the macro is resolved by hand and the expansion (the identifier passed) has no surviving code; main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
