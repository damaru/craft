// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/uchar.c
// tags: portable needs-cpp
// skip: a dg-do preprocess traditional-cpp test whose whole content is `#if defined (__CHAR_UNSIGNED__)` / `#error __CHAR_UNSIGNED__ defined` with a dg-bogus check that __CHAR_UNSIGNED__ is not defined (both -funsigned-char and -fsigned-char given, so plain char is signed); SafeC has no preprocessor, so nothing translatable remains.
