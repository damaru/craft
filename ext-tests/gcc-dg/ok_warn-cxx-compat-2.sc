// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/warn-cxx-compat-2.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=gnu99 -Werror=c++-compat) whose whole content is "#define not !" checked only by the dg-error that identifier 'not' is a special operator name in C++; SafeC has no preprocessor and no such diagnostic, and there are no declarations or statements, so no translatable SafeC content remains.
