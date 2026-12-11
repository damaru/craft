// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-19.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; hand-expanded: "#define A B"
// c-note: then A expands to B, then "#undef A" makes the following
// c-note: #ifdef A false (branch drops, empty anyway); -dU dumps are
// c-note: "#define A B" then "#undef A". SafeC has no preprocessor, so
// c-note: only main remains (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
