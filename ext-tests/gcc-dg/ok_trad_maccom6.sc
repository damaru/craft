// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/maccom6.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess with -CC -traditional-cpp; test only checks that comments in macro definitions do not disturb a #if expression (ONE+TWO against THREE). SafeC has no preprocessor, so the macros and #if are resolved by hand: 1+2==3 takes the else branch, and the output identifier passed has no surviving code; main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
