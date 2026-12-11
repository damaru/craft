// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/redef3.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-DC -DD=1 -DE) whose whole content is macro redefinitions with mismatched token counts (A/B/C/D/E, including command-line definitions), checked only by dg-warning "redefined" and dg-message "previous" diagnostics; there are no declarations or statements, and SafeC has no preprocessor or macros, so nothing translatable remains.
