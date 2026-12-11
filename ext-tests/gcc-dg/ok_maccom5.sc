// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/maccom5.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-CC) whose whole content is '#define def // passed' followed by 'def:', checked only by dg-final scan-file checks that the preprocessed output contains "passed" but not "passed:" (C++ comments converted to C comments when saved in the macro with -CC); SafeC has no preprocessor or -CC comment preservation, so no translatable content remains.
