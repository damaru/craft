// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/redef4.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test whose whole content is a large matrix of macro redefinitions differing only in the spelling of paste/stringify tokens (# vs %:), whitespace around them, or the number of consecutive paste tokens (str/astr/cat/cat3 definitions and #undefs), checked only by dg-warning "redefined" and dg-message "previous definition" diagnostics; there are no declarations or statements, and SafeC has no preprocessor or macros, so nothing translatable remains.
