// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c17-scope-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=c17 -pedantic-errors: CONCAT(x,y) is x ## y.
// CONCAT(:, :) pastes into the "::" token, which C17 does not define, so
// gcc errors there; CONCAT(::, >) pastes into "::>". SafeC has no
// preprocessor and no token pasting, so both expansions are dropped by
// hand; nothing else remains, so the translation is empty and checks clean.
