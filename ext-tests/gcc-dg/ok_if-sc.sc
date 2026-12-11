// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-sc.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; tests that every operator short-circuits in
// c-note: #if lines. Hand-resolved: (2 || 3/0) is 1 (no division),
// c-note: 0 && 3/0 is 0 (no division), 1 ? 0 : 3/0 is 0, 0 ? 3/0 : 2 is 2,
// c-note: and -1 ? 0 && 3/0 : 3/0 + 5 == 5 is (0 && ...) == true branch
// c-note: giving 0, so none of the five dg-bogus #error guards fires.
// c-note: SafeC has no preprocessor, so every #if resolves away and only
// c-note: the empty remainder is left, as in ok_20000207-1.sc.
const X: i32 = 0;
