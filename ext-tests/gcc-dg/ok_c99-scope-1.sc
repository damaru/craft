// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c99-scope-1.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess -std=c99 -pedantic-errors: CONCAT(x,y) is x ## y.
// CONCAT(:, :) pastes into the "::" token, which C99 does not define, so
// gcc errors there (dg-error); CONCAT(::, >) pastes into "::>". SafeC has
// no preprocessor and no token pasting, so both expansions are dropped
// by hand; nothing else remains, so the translation is empty and checks
// clean (as in ok_c11-scope-1.sc, ok_c17-scope-1.sc, ok_c23-scope-1.sc).
