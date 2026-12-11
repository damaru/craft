// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/_Pragma4.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test whose whole content is a macro b expanding to `foo _Pragma("bar") baz` applied as `a b c`, checked only by a dg-final scan that the preprocessed output contains a #pragma bar line; SafeC has no preprocessor or _Pragma, so nothing translatable remains.
