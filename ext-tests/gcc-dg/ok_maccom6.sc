// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/maccom6.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-CC) whose whole content is '#define ONE 1 /* one */' / '#define TWO 2 /* two */' / '#define THREE 3 /* three */' and an '#if (ONE + TWO) != THREE' with 'failed'/'passed' branches, checked only by a dg-final scan-file that the preprocessed output contains "passed" (expressions with comment-carrying macros under -CC); SafeC has no preprocessor or -CC comment preservation, so no translatable content remains.
