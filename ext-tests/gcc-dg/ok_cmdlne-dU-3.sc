// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-3.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; A is defined as B by
// c-note: "#define A B", so the #ifndef A branch drops and the only -dU
// c-note: dump line is "#define A B"; SafeC has no preprocessor, so the
// c-note: expansion is recorded here and only main remains (compile-only
// c-note: C file, no main originally).
const A: i32 = 0;
fn main() -> i32 {
    return 0;
}
