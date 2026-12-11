// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu11-elifdef-3.c
// tags: portable needs-cpp gnu11
// c-note: dg-do preprocess -std=gnu11 -pedantic: same selection as
// c-note: c23-elifdef-1 (#if 0 skips to #elifdef A, taken M1=1, and
// c-note: to #elifndef B, taken M2=2; the B/A branches skip; no
// c-note: #error fires), plus dg-warnings that the directives are a
// c-note: GCC extension before C23. SafeC has no preprocessor and
// c-note: no such warnings, so every directive resolves away by
// c-note: hand; nothing else remains, so the translation is empty
// c-note: and checks clean.
