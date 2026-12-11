// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr35313.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do preprocess test (-std=c99 -pedantic-errors) whose content is "extern int x;" plus two #if lines with ?: expressions ("#if 0 ? 3,4 : 2", "#if 1 ? 0 : 1 ? 1/0 : 1/0") that only check the libcpp parser does not crash on ?:/comma/division in #if; SafeC has no preprocessor or #if, so no translatable content remains.
