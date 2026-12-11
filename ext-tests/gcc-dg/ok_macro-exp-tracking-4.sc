// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/macro-exp-tracking-4.c
// tags: portable needs-cpp
// skip: a dg-do compile test (-fshow-column -ftrack-macro-expansion=2), the twin of macro-exp-tracking-3.c, whose whole content is '#define SQUARE(A) A * A' and 'foo() { SQUARE (1 << 0.1); }', checked only by the dg-message "invalid operands to binary <<" diagnostic at column 13 of the expansion; the expanded expression '1 << 0.1' has no SafeC spelling (shifts require integers) and SafeC has no preprocessor or macro-expansion tracking, so no translatable content remains.
