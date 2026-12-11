// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c23-elifdef-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=c23 -pedantic-errors: #elifdef/#elifndef
// selection with A defined and B undefined. Hand-resolved: #if 0 skips to
// #elifdef A (taken, M1=1) and to #elifndef B (taken, M2=2); the #elifdef B
// and #elifndef A branches are skipped, the trailing #if 1 groups make
// #elifdef x * y / #elifndef ! relaxed-syntax no-ops, and no #error fires.
// SafeC has no preprocessor, so every directive resolves away by hand;
// nothing else remains, so the translation is empty and checks clean.
