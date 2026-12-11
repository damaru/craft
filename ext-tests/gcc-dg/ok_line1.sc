// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line1.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is a '#line 10 "baz"' directive followed by the token 'wibble', checked only by a scan-file for 'baz' in the preprocessed output. SafeC has no preprocessor and no #line directive, so no translatable content remains.
