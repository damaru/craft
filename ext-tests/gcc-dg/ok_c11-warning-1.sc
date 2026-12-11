// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c11-warning-1.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-std=c11 -pedantic-errors) whose whole content is "#warning example text" with a dg-warning check ("example text") plus a dg-error check ("'#warning' before C23 is a GCC extension", pedantic); SafeC has no #warning preprocessor directive and no translatable code remains.
