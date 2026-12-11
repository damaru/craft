// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/recurse-2.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess (traditional cpp) test whose whole content is four recursive function-like macros (foo()/bar()/baz()/a(x)) and their invocations, checked only by dg-error "detected recursion" diagnostics (and one dg-bogus absence check); SafeC has no preprocessor or macros, so nothing translatable remains.
