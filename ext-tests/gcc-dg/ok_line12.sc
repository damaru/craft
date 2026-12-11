// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line12.c
// tags: portable needs-cpp
// skip: dg-do preprocess test (-pedantic, PR c/99325) whose whole content is '#line 9223372036854775807' plus '#pragma message "foo"', checked only by dg-warnings for the out-of-range line number and the pragma. SafeC has no preprocessor, no #line directive and no #pragma, so no translatable content remains.
