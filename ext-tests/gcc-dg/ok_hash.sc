// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/hash.c
// tags: portable needs-cpp
// c-note: dg-do preprocess (traditional cpp): #define foo to a
// c-note: comment (empty and non-empty), each guarded by #ifndef,
// c-note: with dg-bogus checks that no "(start|end) of macro" paste
// c-note: diagnostic fires. SafeC has no preprocessor, comments are
// c-note: not tokens, and there is no token pasting, so every
// c-note: directive resolves away by hand; nothing else remains,
// c-note: so the translation is empty and checks clean.
