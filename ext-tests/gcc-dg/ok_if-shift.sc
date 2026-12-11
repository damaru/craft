// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-shift.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; tests the shift operators in #if lines.
// c-note: Hand-resolved: 1 << 4 == 16, 19 >> 2 == 4, the preprocessor
// c-note: reads a negative shift count as the opposite shift
// c-note: (17 << -2 == 17 >> 2 == 4 and 25 >> -2 == 25 << 2 == 100), so
// c-note: none of the four dg-bogus #error guards fires. SafeC has no
// c-note: preprocessor (and traps on a negative runtime shift count), so
// c-note: every #if resolves away by hand and only the empty remainder
// c-note: is left, as in ok_20000207-1.sc.
const X: i32 = 0;
