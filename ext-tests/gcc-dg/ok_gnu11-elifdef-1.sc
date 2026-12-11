// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu11-elifdef-1.c
// tags: portable needs-cpp gnu11
// c-note: dg-do preprocess -std=gnu11: the whole test is
// c-note: #include "c23-elifdef-1.c". Hand-resolved (see
// c-note: ok_c23-elifdef-1.sc): #if 0 skips to #elifdef A (taken,
// c-note: M1=1) and to #elifndef B (taken, M2=2); the #elifdef B
// c-note: and #elifndef A branches are skipped, the trailing #if 1
// c-note: groups make #elifdef x * y / #elifndef ! relaxed-syntax
// c-note: no-ops, and no #error fires. SafeC has no preprocessor, so
// c-note: every directive resolves away by hand; nothing else
// c-note: remains, so the translation is empty and checks clean.
