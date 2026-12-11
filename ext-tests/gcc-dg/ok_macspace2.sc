// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macspace2.c
// tags: portable needs-cpp c99
// skip: dg-do preprocess diagnostic test (PR preprocessor/19475): the file is a long table of "#define <name><punctuator>" lines checked only for dg-error "requires whitespace"/"missing terminating" diagnostics, ending in "int dummy;"; SafeC has no preprocessor or diagnostics, so nothing translatable remains. The dummy global is not carried over: a file with only a skip directive is the established shape for such tests.
