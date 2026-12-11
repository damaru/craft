// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mac-dir-2.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test whose whole content is '#define f(x) x' followed by 'f (' / '#if 1' / '1)' / '#endif', checked only by the dg-error "not portable" diagnostic for a directive in macro arguments; SafeC has no preprocessor or macro arguments, so no translatable content remains.
