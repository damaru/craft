// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/tr-warn3.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess; test only checks -Wtraditional indentation warnings inside taken and untaken #if clauses. SafeC has no preprocessor, so the directives are dropped by hand. main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
