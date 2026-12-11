// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/recurse-3.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess (traditional cpp) test whose whole content is macros that look recursive but are not (g/f/foo/mac/mac2/macro definitions and invocations, ending in a bare `macro mac2` line) checked only by dg-bogus "detected recursion" absence diagnostics; there are no declarations or statements, and SafeC has no preprocessor or macros, so nothing translatable remains.
