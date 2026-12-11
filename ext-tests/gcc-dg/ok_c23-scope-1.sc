// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c23-scope-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=c23 -pedantic-errors: CONCAT(x,y) is x ## y.
// CONCAT(:, :) pastes into the C23 scope token ::, which is valid; CONCAT(::, >)
// pastes into "::>", which still does not give a valid preprocessing token,
// so gcc errors there (dg-error). SafeC has no preprocessor, no token pasting
// and no :: scope token, so both expansions are dropped by hand; nothing else
// remains, so the translation is empty and checks clean.
