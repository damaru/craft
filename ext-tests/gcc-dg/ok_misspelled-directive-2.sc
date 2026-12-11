// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/misspelled-directive-2.c
// tags: portable needs-cpp
// c-note: dg-do preprocess with -fdiagnostics-show-caret; tests the
// c-note: diagnostics and fix-it hints for misspelled directives:
// c-note: #endfi ("did you mean #endif?" with caret fix-it) and
// c-note: #this_does_not_match_anything (no suggestion offered).
// c-note: SafeC has no preprocessor, caret diagnostics, or fix-it
// c-note: hints, so the directives are dropped by hand; the only
// c-note: declaration, int make_non_empty;, becomes a
// c-note: zero-initialized item-level var (the lone-declaration
// c-note: shape of ok_assert1.sc).
var make_non_empty: i32 = 0;
