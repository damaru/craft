// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cxxcom1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -pedantic -std=gnu89; the whole test is two
// c-note: // comments warning "style comment" once in gnu89 (the second is
// c-note: dg-bogus), checked by scan-file-not for "is not in C89" in the
// c-note: preprocessed output; SafeC has no preprocessor and its comments
// c-note: are //, so nothing translatable remains beyond main.
fn main() -> i32 {
    return 0;
}
