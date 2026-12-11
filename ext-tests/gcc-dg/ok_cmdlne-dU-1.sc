// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; A is never defined, so the
// c-note: #ifdef A branch drops (empty anyway) and the only -dU dump
// c-note: line is "#undef A"; SafeC has no preprocessor, so the
// c-note: expansion is recorded here and only main remains
// c-note: (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
