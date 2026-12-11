// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu11-warning-3.c
// tags: portable needs-cpp gnu11
// c-note: dg-do preprocess -std=gnu11 -Wc11-c23-compat: a lone
// c-note: #warning example text, diagnosed as a warning carrying
// c-note: the text and as a compat warning that #warning before
// c-note: C23 is a GCC extension. SafeC has no preprocessor and no
// c-note: #warning directive, so nothing remains; the translation
// c-note: is empty and checks clean.
