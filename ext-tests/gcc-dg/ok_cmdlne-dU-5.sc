// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-5.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; A and B are never
// c-note: defined, so both #ifdef branches drop and the only -dU dump
// c-note: line is "#undef A"; SafeC has no preprocessor, so only main
// c-note: remains (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
