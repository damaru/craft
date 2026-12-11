// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/normalize-1.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=c99) whose whole content is bare UCN tokens (\u00AA, \u0F43, a\u05B8..., \u212A, \u03AC, Hangul jamo sequences) checked only by "not in NFC" dg-warning diagnostics; SafeC has no preprocessor or UCNs and there are no declarations or statements, so no translatable content remains.
