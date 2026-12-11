// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-12.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; "#define A 1" then "#if A"
// c-note: is true (A expands to 1), so the branch is taken (empty
// c-note: anyway) and the only -dU dump line is "#define A 1". SafeC
// c-note: has no preprocessor, so the expansion is recorded here and
// c-note: only main remains (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
