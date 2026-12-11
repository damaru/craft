// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr30805.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do preprocess test (-std=gnu89) whose whole content is "#define A(x,...) x,##__VA_ARGS__" and its invocation "A(1)"; the test only checks that token pasting past the empty variadic argument does not ICE. SafeC has no preprocessor, no macros and no token pasting, so no translatable content remains.
