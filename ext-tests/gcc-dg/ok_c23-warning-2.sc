// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c23-warning-2.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test whose whole content is "#warning example text" with dg-warning checks ("example text" and "'#warning' before C23 is a GCC extension" under -Wc11-c23-compat); SafeC has no #warning preprocessor directive and no translatable code remains.
