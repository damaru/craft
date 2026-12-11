// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-8.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; hand-expanded: A(x) is
// c-note: "B x" and C is D, so A(C) expands to B D; -dU dumps are
// c-note: "#define A(x) B x" / "#define C D"; SafeC has no preprocessor,
// c-note: so only main remains (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
