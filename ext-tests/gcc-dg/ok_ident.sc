// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ident.c
// tags: portable needs-cpp
// c-note: dg-do compile; the whole test is #ident "this is an ident"
// c-note: (deprecated, -Wno-deprecated) plus int dummy(void) { return 12; }.
// c-note: SafeC has no preprocessor or #ident directive, so it is dropped
// c-note: by hand; the surviving function is translated verbatim (compile-only
// c-note: C file, no main originally, none added).
fn dummy() -> i32 {
    return 12;
}
