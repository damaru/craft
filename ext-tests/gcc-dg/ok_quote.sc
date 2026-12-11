// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/quote.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess (traditional cpp) test whose whole content is two bare unterminated quotes ('x and "x) after dg-bogus comments, checking only that no "unterminated" diagnostic appears when only preprocessing; there are no declarations or statements, and SafeC has no preprocessor, so nothing translatable remains.
