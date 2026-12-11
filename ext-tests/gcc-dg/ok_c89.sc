// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c89.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-std=c89) whose whole content is "#if 1LL" / "#endif" (baseline for c89-pedantic.c, expecting no diagnostic); SafeC has no preprocessor, and nothing outside the conditional remains, so there is no translatable content.
