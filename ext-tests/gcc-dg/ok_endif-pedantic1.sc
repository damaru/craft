// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/endif-pedantic1.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-pedantic -Wno-endif-labels) whose whole content is nested "#if 1 / #if 0 / #else foo / #endif / / #endif" with empty branches, checked only by dg-bogus checks that no "extra tokens" warning fires; SafeC has no preprocessor, every conditional resolves by hand to nothing, and there are no declarations or statements, so no translatable content remains.
