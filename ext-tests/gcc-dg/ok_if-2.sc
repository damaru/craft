// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-2.c
// tags: portable needs-cpp
// c-note: dg-do preprocess (-pedantic-errors); tests character-constant
// c-note: recognition in #if lines. Hand-resolved: 'a' == 'a',
// c-note: '\001' == 1, '\x12' == 0x12, 'a' == L'a' and L'\x1234' == 0x1234
// c-note: all hold (wide literal 0xfeed), so none of the dg-bogus #error
// c-note: guards fires. The remaining lines are dg-warning/dg-error forms
// c-note: with no SafeC counterpart: multi-character 'abcd'/'abcdefghi' and
// c-note: the empty '' character constant. SafeC has no preprocessor, so
// c-note: every #if resolves away and only the empty remainder is left, the
// c-note: same shape as ok_20000207-1.sc.
const X: i32 = 0;
