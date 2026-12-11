// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu99-scope-1.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess -std=gnu99 -pedantic-errors: CONCAT(x,y) is
// c-note: x ## y. CONCAT(:, :) pastes into the "::" token, which gnu99
// c-note: accepts as a GNU extension; CONCAT(::, >) pastes into "::>",
// c-note: which still does not give a valid preprocessing token, so gcc
// c-note: errors there (dg-error). SafeC has no preprocessor, no token
// c-note: pasting and no :: scope token, so both expansions are dropped
// c-note: by hand; nothing else remains, so the translation is empty and
// c-note: checks clean (as in ok_c99-scope-1.sc).
