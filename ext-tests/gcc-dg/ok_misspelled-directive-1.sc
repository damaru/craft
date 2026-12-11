// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/misspelled-directive-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess; tests the diagnostics for misspelled
// c-note: directives: an unterminated #ifndef SOME_GUARD, #endfi
// c-note: ("did you mean #endif?") and #deifne FOO ("did you mean
// c-note: #define?"). SafeC has no preprocessor and no such
// c-note: diagnostics, so the directives are dropped by hand; the
// c-note: only declaration, int make_non_empty;, becomes a
// c-note: zero-initialized item-level var (the lone-declaration
// c-note: shape of ok_assert1.sc).
var make_non_empty: i32 = 0;
