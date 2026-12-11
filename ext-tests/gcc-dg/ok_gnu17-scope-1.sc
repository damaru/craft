// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu17-scope-1.c
// tags: portable needs-cpp c17
// c-note: dg-do preprocess -std=gnu17 -pedantic-errors: CONCAT(x,y) is
// c-note: x ## y. CONCAT(:, :) pastes into the "::" token, which GNU17
// c-note: defines; CONCAT(::, >) pastes into "::>", not a valid
// c-note: preprocessing token (dg-error). SafeC has no preprocessor
// c-note: and no token pasting, so both expansions are dropped by
// c-note: hand; nothing else remains, so the translation is empty
// c-note: and checks clean (as in ok_c11-scope-1.sc).
