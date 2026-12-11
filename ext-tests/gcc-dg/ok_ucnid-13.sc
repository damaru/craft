// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-13.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=c99 -dD) whose whole content is a single `#define \u00c1 1`, checked only by a dg-final scan-file for the UCN spelling "\\U000000c1" (not UTF-8) in the -dD output; SafeC has no preprocessor, macros, UCNs or -dD mode, so nothing translatable remains.
