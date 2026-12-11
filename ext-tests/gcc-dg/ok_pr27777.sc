// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr27777.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do preprocess test (-trigraphs -Wall) whose whole content is "#error \"BUG??!\"" plus dg-error/dg-warning checks for the trigraph diagnostic; SafeC has no preprocessor, no #error and no trigraphs, so no translatable content remains.
