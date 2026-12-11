// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line6.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (PR 28079) whose whole content is two #line directives with out-of-range line numbers ('#line 18446744073709551616' and '#line 12312312312435'), each checked only by a dg-warning "line number out of range"; SafeC has no preprocessor or #line directive, so no translatable content remains.
