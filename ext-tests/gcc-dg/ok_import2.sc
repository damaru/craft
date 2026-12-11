// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/import2.c
// tags: portable needs-cpp
// skip: dg-do preprocess test (-Wno-deprecated) that import2.h is included only once: the header is #ifdef BUG #error / #define BUG, and the .c includes it, #imports it, then includes it again; the second and third inclusions must not fire the #error. SafeC has no preprocessor, #import, or include-once semantics, so the whole test is preprocessor directives with no translatable content.
