// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/counter-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; hand-expanded __COUNTER__: "#define counter
// c-note: __COUNTER__" is not an expansion, then "#if __COUNTER__ != 0"
// c-note: expands it to 0, "#if counter != 1" expands counter (hence
// c-note: __COUNTER__) to 1, and "#if __COUNTER__ != 2" expands it to 2,
// c-note: so no #error fires; SafeC has no preprocessor, so the expanded
// c-note: values are recorded here and only main remains (compile-only
// c-note: C file, no main originally).
fn main() -> i32 {
    return 0;
}
