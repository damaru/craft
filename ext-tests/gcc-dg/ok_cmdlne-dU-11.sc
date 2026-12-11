// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-11.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; "#define A B" then "#if 0"
// c-note: disables the A token entirely, so the preprocessed output is
// c-note: empty and there is no -dU dump line at all (A is defined, so
// c-note: not even "#undef A"). SafeC has no preprocessor, so only main
// c-note: remains (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
