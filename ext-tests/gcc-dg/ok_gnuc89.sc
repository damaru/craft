// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnuc89.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=gnu89: a lone #if 1LL with no
// c-note: diagnostics (long long is a GNU extension accepted
// c-note: silently without -pedantic). SafeC has no preprocessor,
// c-note: so the directive resolves away by hand; nothing else
// c-note: remains, so the translation is empty and checks clean.
