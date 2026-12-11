// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnuc99.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess -std=gnu99: a lone #if 1LL with no
// c-note: diagnostics (long long is standard C99). SafeC has no
// c-note: preprocessor, so the directive resolves away by hand;
// c-note: nothing else remains, so the translation is empty and
// c-note: checks clean.
