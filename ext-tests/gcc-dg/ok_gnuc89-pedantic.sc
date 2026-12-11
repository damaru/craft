// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnuc89-pedantic.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=gnu89 -pedantic: a lone #if 1LL,
// c-note: diagnosed with a "long long" warning (long long is a
// c-note: GNU extension in C89 and warned about under -pedantic).
// c-note: SafeC has no preprocessor and no such warning, so the
// c-note: directive resolves away by hand; nothing else remains,
// c-note: so the translation is empty and checks clean.
