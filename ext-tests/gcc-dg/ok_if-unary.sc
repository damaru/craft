// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-unary.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; tests the unary operators in #if lines.
// c-note: Hand-resolved: 1 + + + 1 is nonzero, 8 - +3 == +4 + +1 (5 == 5),
// c-note: -2 - -1 == -1, ~0 == -1, !0 && (!1 == 0) && !!1 == 1,
// c-note: ~~8 == 8, and 5 + +!-4 == 5 (!-4 is 0), so none of the six
// c-note: dg-bogus #error guards fires. SafeC has no preprocessor, so
// c-note: every #if resolves away by hand and only the empty remainder
// c-note: is left, as in ok_20000207-1.sc.
const X: i32 = 0;
