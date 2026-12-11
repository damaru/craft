// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line9.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-pedantic, bug 97602) whose whole content is the single directive '#line 5000000000', checked only by a dg-warning "line number out of range" for the #line overflow; SafeC has no preprocessor or #line directive, so no translatable content remains.
