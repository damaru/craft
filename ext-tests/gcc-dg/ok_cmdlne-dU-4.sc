// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-4.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; A is never defined, so
// c-note: "#if defined(A)" is false, its branch drops, and the only -dU
// c-note: dump line is "#undef A"; SafeC has no preprocessor, so the
// c-note: expansion is recorded here and only main remains (compile-only
// c-note: C file, no main originally).
fn main() -> i32 {
    return 0;
}
