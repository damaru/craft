// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c23-scope-2.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-std=c23 -pedantic-errors -P) whose whole content is the macro definitions COLON()/TEST() and the single invocation TEST()COLON()COLON()TEST(), checked only by a dg-final scan-file that the preprocessed output contains "ABC: :ABC" (a space inserted between the two ':' tokens); SafeC has no preprocessor, macros or :: token and no preprocessed-output scan, so nothing translatable remains.
