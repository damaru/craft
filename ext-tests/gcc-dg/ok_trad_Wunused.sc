// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/Wunused.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess with -Wunused-macros -traditional-cpp; test only checks unused-macro warnings. SafeC has no preprocessor, so the macro definitions and uses are dropped by hand. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
