// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/redef2.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-ansi -Wall) whose whole content is macro redefinitions with significant differences (mac/ro/va/foo), checked only by dg-warning "redefined" and dg-message "previous" diagnostics; there are no declarations or statements, and SafeC has no preprocessor or macros, so nothing translatable remains.
