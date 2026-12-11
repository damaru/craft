// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-14.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=c99 -dD) whose whole content is a single `#define a \u00c1`, checked only by a dg-final scan-file for the original UCN spelling "\\u00c1" in the -dD output; SafeC has no preprocessor, macros, UCNs or -dD mode, so nothing translatable remains.
