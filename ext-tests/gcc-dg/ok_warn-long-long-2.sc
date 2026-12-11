// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/warn-long-long-2.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=gnu99 -Wtraditional -Werror=long-long) whose whole content is "#if 0LL" / "#endif" with an empty body, checked only by dg-error diagnostics that traditional C rejects the LL suffix and that this uses a C99 long long constant; SafeC has no preprocessor, no #if and no such diagnostics, and the group resolves by hand to nothing with no declarations or statements, so no translatable SafeC content remains.
