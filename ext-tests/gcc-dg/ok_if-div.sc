// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-div.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; the whole file is the single line
// c-note: "#if (-1)/2" (empty body, only checks it preprocesses without
// c-note: error). Hand-resolved: (-1)/2 is 0 in preprocessor arithmetic
// c-note: (truncation toward zero), so the branch is taken-empty and
// c-note: nothing survives; SafeC has no preprocessor, so the
// c-note: translation is the empty remainder, as in ok_20000207-1.sc.
const X: i32 = 0;
