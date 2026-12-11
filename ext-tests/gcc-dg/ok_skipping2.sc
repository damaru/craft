// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/skipping2.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is nested #if 0 blocks with excess tokens (#else foo / #endif foo / #endif bar), checked only by dg-bogus "extra tokens" (skipped blocks) and one dg-error "extra tokens" after the final #endif; SafeC has no preprocessor, every conditional resolves by hand to nothing, and there are no declarations or statements, so nothing translatable remains.
