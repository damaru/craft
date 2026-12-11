// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c11-scope-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=c11 -pedantic-errors: CONCAT(x,y) is x ## y.
// CONCAT(:, :) pastes into the "::" token, which C11 does not define, so
// gcc errors there ("does not give a valid preprocessing token", dg-error);
// CONCAT(::, >) pastes into "::>". SafeC has no preprocessor and no token
// pasting, so both expansions are dropped by hand; nothing else remains, so
// the translation is empty and checks clean (as in ok_c17-scope-1.sc and
// ok_c23-scope-1.sc).
