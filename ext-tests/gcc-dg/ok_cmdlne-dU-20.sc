// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-20.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; hand-expanded: "#define
// c-note: A(x) x" then A(B) substitutes its argument, giving the bare
// c-note: tokens "A B" (the unexpanded A is the macro name left by
// c-note: rescanning, per the scan-file expectation); SafeC has no
// c-note: preprocessor, so only main remains (compile-only C file, no
// c-note: main originally).
fn main() -> i32 {
    return 0;
}
