// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-14-utf8.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=c99 -dD) whose whole content is a single `#define a Á`, checked only by a dg-final scan-file for the original UTF-8 spelling "Á" in the -dD output; SafeC has no preprocessor, macros or -dD mode, so nothing translatable remains.
