// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu11-warning-2.c
// tags: portable needs-cpp gnu11
// c-note: dg-do preprocess -std=gnu11 -pedantic: a lone #warning
// c-note: example text, diagnosed as a warning carrying the text
// c-note: and as a pedantic warning that #warning before C23 is a
// c-note: GCC extension. SafeC has no preprocessor and no #warning
// c-note: directive, so nothing remains; the translation is empty
// c-note: and checks clean.
