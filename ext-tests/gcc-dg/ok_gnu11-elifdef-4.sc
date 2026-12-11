// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu11-elifdef-4.c
// tags: portable needs-cpp gnu11
// c-note: dg-do preprocess -std=gnu11 -pedantic-errors: same
// c-note: selection as c23-elifdef-1 (#if 0 skips to #elifdef A,
// c-note: taken M1=1, and to #elifndef B, taken M2=2; the B/A
// c-note: branches skip; no #error fires), plus dg-errors that the
// c-note: directives are a GCC extension before C23. SafeC has no
// c-note: preprocessor and no diagnostics channel for these, so
// c-note: every directive resolves away by hand; nothing else
// c-note: remains, so the translation is empty and checks clean.
