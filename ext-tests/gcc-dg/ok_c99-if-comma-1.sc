// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c99-if-comma-1.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess -std=iso9899:1999 -pedantic-errors; the test
// c-note: is two conditional groups: "#if (1, 2) / #endif" (dg-error on
// c-note: the evaluated comma) and "#if 1 || (1, 2) / #endif" (the comma
// c-note: sits in an unevaluated subexpression, no error). SafeC has no
// c-note: preprocessor, so both #ifs are resolved by hand: (1, 2) is 2,
// nonzero, and 1 || (1, 2) is true, so both groups are taken, and both
// c-note: contribute no code. Nothing translatable remains beyond an
// c-note: empty main (no C main).
fn main() -> i32 {
    return 0;
}
