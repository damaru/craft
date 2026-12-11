// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/_Pragma5.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test whose whole content is the ##-pasting macros ALPHA/BETA composed with _Pragma("moose") in GAMMA(baz);, checked only by a dg-final scan for `alpha_baz beta_baz;` in the preprocessed output; SafeC has no preprocessor, no _Pragma and no ## pasting, so nothing translatable remains.
