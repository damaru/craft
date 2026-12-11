// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu11-warning-1.c
// tags: portable needs-cpp gnu11
// c-note: dg-do preprocess -std=gnu11 -pedantic-errors: a lone
// c-note: #warning example text, diagnosed as a warning carrying the
// c-note: text and as an error that #warning before C23 is a GCC
// c-note: extension. SafeC has no preprocessor and no #warning
// c-note: directive, so nothing remains; the translation is empty
// c-note: and checks clean.
