// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-7.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; hand-expanded: "#define A B"
// c-note: then A expands to B, "#undef A" / "#define A C" then A expands
// c-note: to C; preprocessed output is B then C with -dU dumps
// c-note: "#define A B" / "#define A C"; SafeC has no preprocessor, so
// c-note: only main remains (compile-only C file, no main originally).
const A1: i32 = 0;
fn main() -> i32 {
    return 0;
}
