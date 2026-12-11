// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/maccom2.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-CC) whose whole content is '#define/**/def passed' followed by the bare token 'def', checked only by a dg-final scan-file that the preprocessed output contains "passed" (comments between #define and the macro identifier treated as whitespace with -CC); SafeC has no preprocessor or -CC comment preservation, so no translatable content remains.
