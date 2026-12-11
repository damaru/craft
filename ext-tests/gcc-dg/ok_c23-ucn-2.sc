// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c23-ucn-2.c
// tags: portable needs-cpp
// skip: the -Wc11-c23-compat twin of c23-ucn-1.c (-std=c23): the same matrix of code points (0x00-0xa0, surrogates, >0x10ffff) as universal-character-names in #if lines and void * initialisers, checked only for "is not a valid universal character" warnings (except $ 0x24, @ 0x40 and ` 0x60, still valid in identifiers); SafeC has no preprocessor or UCNs, and the valid code points define only unused variables, so no translatable content remains.
