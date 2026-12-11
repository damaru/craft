// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu23-warning-1.c
// tags: portable needs-cpp c23
// c-note: dg-do preprocess -std=gnu23 -pedantic-errors: a lone
// c-note: #warning example text, diagnosed only as a warning
// c-note: carrying the text (#warning is standard in C23). SafeC
// c-note: has no preprocessor and no #warning directive, so
// c-note: nothing remains; the translation is empty and checks
// c-note: clean.
