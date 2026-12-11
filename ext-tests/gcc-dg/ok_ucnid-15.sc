// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-15.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=c99 -dD) whose whole content is a single function-like `#define a(\u00c1) x:\u00C1:y:\u00c1:z`, checked only by a dg-final scan-file for the original UCN spellings in the -dD output; SafeC has no preprocessor, macros, UCNs or -dD mode, so nothing translatable remains.
