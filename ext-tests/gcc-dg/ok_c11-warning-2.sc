// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c11-warning-2.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-std=c11 -pedantic) whose whole content is "#warning example text" with dg-warning checks ("example text" and "'#warning' before C23 is a GCC extension"); SafeC has no #warning preprocessor directive and no translatable code remains.
