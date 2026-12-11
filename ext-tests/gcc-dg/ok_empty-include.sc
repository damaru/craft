// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/empty-include.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test whose whole content is "#include \"\"" (dg-error "10:empty" for the empty filename, PR 17610) plus "int x;"; SafeC has no preprocessor and no #include, hand-resolving the directive leaves only the unused x declaration, so no translatable content remains.
