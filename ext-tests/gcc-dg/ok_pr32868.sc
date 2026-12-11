// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr32868.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do preprocess test whose whole content is two identical "#define __STDC_FORMAT_MACROS 1" lines; the test only checks that redefining the macro with the same body is accepted. SafeC has no preprocessor or macros, so no translatable content remains.
