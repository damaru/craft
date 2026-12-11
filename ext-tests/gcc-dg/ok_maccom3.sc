// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/maccom3.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-CC) whose whole content is '#define def(x /**/, y) passed' followed by 'def(x,y)', checked only by a dg-final scan-file that the preprocessed output contains "passed" (comments in the macro parameter list ignored with -CC); SafeC has no preprocessor or -CC comment preservation, so no translatable content remains.
