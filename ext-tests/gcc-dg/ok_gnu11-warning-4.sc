// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu11-warning-4.c
// tags: portable needs-cpp gnu11
// c-note: dg-do preprocess -std=gnu11: a lone #warning example
// c-note: text, diagnosed only as a warning carrying the text (the
// c-note: extension is not diagnosed by default). SafeC has no
// c-note: preprocessor and no #warning directive, so nothing
// c-note: remains; the translation is empty and checks clean.
