// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000301-1.c
// tags: portable needs-cpp
// skip: dg-do preprocess crash regression for indented empty definitions. The whole file is " #define _LIBC_LIMITS_H_ /* nothing */" — one leading space, empty replacement list. Hand-resolved, the definition expands to nothing and _LIBC_LIMITS_H_ is never used; no translatable SafeC content remains.