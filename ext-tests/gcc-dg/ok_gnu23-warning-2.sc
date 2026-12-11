// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu23-warning-2.c
// tags: portable needs-cpp c23
// c-note: dg-do preprocess -std=gnu23 -pedantic-errors
// c-note: -Wc11-c23-compat: a lone #warning example text,
// c-note: diagnosed as a warning carrying the text and as a compat
// c-note: warning that #warning before C23 is a GCC extension.
// c-note: SafeC has no preprocessor and no #warning directive, so
// c-note: nothing remains; the translation is empty and checks
// c-note: clean.
