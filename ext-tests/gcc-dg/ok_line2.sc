// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line2.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is four #line directives ('#line 1', '#line 0', '#line 2', '#line 32768'), the middle spellings checked only by dg-errors for line numbers out of range. SafeC has no preprocessor and no #line directive, so no translatable content remains.
