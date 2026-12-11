// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-oppr2.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is the single line "#if 1 ? 2 : 3 , 0" with an empty #error body, checking that the comma operator has lower precedence than ?: in #if expressions; SafeC has no preprocessor and no comma operator in the C-equivalent subset, so no translatable content remains.
