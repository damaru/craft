// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c90-pedantic.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-std=c90 -pedantic) whose whole content is "#if 1LL" / "#endif", checking only the cpp "long long" pedantic warning for the 1LL literal in a preprocessor conditional; SafeC has no preprocessor and no such diagnostic, and nothing outside the conditional remains, so there is no translatable content.
