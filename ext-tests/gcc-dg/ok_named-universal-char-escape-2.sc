// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/named-universal-char-escape-2.c
// tags: portable needs-cpp c99
// skip: a dg-do compile test (-std=gnu99 -pedantic-errors) whose whole content is typedef __CHAR32_TYPE__ char32_t plus const char32_t *a = U"\N{ETHIOPIC SYLLABLE SEE}", checked only by the dg-error that named universal character escapes are valid only in newer standards; SafeC has no char32_t/U-string type and no \N{} named escapes, so no translatable content remains.
