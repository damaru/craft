// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macro5.c
// tags: portable needs-cpp
// skip: dg-do preprocess test only: the whole file is a #define/#if/#error probe on simulated varargs macros (BLAH(0) expands to 42, so the #error is not taken); it has no declarations or executable content, and SafeC has no preprocessor, so nothing remains to translate.
