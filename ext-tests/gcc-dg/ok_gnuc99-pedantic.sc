// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnuc99-pedantic.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess -std=gnu99 -pedantic: a lone #if 1LL
// c-note: with no diagnostics (long long is standard C99). SafeC
// c-note: has no preprocessor, so the directive resolves away by
// c-note: hand; nothing else remains, so the translation is empty
// c-note: and checks clean.
