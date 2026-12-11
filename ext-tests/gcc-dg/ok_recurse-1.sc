// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/recurse-1.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess (traditional cpp) test whose whole content is two self-recursive object-like macros (#define foo foo; foo and #define bar a bar b; bar) checked only by dg-error "detected recursion" diagnostics; SafeC has no preprocessor or macros, so nothing translatable remains.
