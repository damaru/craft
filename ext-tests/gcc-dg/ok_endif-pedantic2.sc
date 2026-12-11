// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/endif-pedantic2.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-Wno-endif-labels -pedantic-errors -Wendif-labels) whose whole content is nested "#if 1 / #if 0 / #else foo / #endif / / #endif" with empty branches, checked only by dg-error checks that "extra tokens" fires after #else and #endif; SafeC has no preprocessor and no such diagnostics, every conditional resolves by hand to nothing, and there are no declarations or statements, so no translatable content remains.
