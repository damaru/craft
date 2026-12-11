// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c11-warning-3.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test whose whole content is the "#warning example text" directive, checked only for the "example text" warning and the -Wc11-c23-compat diagnostic; SafeC has no preprocessor, so the #warning resolves to nothing and no translatable content remains.
