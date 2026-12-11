// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-13.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; A is never defined, so both
// c-note: #ifdef A branches drop (empty anyway) and the only -dU dump
// c-note: line is "#undef A" (dumped once, for the first test). SafeC
// c-note: has no preprocessor, so the expansion is recorded here and
// c-note: only main remains (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
