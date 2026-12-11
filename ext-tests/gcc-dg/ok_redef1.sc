// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/redef1.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test whose whole content is macro redefinitions differing only in whitespace/comments (foo and quux), checked only by dg-bogus "redefined"/"previous def" absence diagnostics; there are no declarations or statements, and SafeC has no preprocessor or macros, so nothing translatable remains.
