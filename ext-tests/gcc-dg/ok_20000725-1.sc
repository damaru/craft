// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000725-1.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is "#define foo(x, y, defined) bar(x, y, defined)" — a macro definition never invoked, checking only that cpp accepts a parameter named "defined". SafeC has no preprocessor/macros, so no translatable content remains.
