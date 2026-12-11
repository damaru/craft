// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c23-ucn-1.c
// tags: portable needs-cpp
// skip: a dg-do compile test (-std=c23 -pedantic-errors) whose whole content is a matrix of code points (0x00-0xa0, surrogates, >0x10ffff) as universal-character-names in #if lines and void * initialisers, checked only for "is not a valid universal character" / "is outside the UCS codespace" diagnostics in C23 and permitted in C17; SafeC has no preprocessor or UCNs, and the valid code points define only unused variables, so no translatable content remains.
