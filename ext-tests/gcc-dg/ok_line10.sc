// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line10.c
// tags: portable needs-cpp
// skip: dg-do preprocess test (-pedantic, bug 97602) whose whole content is the single directive '#line 4294967296', checked only by a dg-warning "line number out of range". SafeC has no preprocessor and no #line directive, so no translatable content remains.
