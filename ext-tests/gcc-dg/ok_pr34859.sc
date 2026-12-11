// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr34859.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do preprocess test (PR c++/34859) whose whole content is two pairs of identical redefinitions ("#define __STDC_CONSTANT_MACROS 1" twice, "#define __STDC_LIMIT_MACROS 1" twice); the test only checks that redefining these macros with the same body is accepted. SafeC has no preprocessor or macros, so no translatable content remains.
