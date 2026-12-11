// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/poison.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test whose whole content is #pragma GCC poison directives and uses/definitions of the poisoned identifiers foo..foo6 (including the invalid +++ poison and poison after #define foo6), checked only by the cpp dg-error/dg-warning diagnostics; there is no translatable SafeC content.
