// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-9.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; hand-expanded: A is B and
// c-note: B is C, so A expands to C; -dU dumps are "#define B C" then
// c-note: "#define A B"; SafeC has no preprocessor, so only main remains
// c-note: (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
