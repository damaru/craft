// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/maccom4.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-CC) whose whole content is '#define def /* passed */' followed by the bare token 'def', checked only by a dg-final scan-file that the preprocessed output contains "passed" (the comment saved in the macro and copied to output on expansion with -CC); SafeC has no preprocessor or -CC comment preservation, so no translatable content remains.
