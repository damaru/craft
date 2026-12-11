// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c11-elifdef-1.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=c11 -pedantic-errors: #elifdef/#elifndef are
// not in C11 (they are C23 directives; gcc accepts them as a silent
// extension, verified with gcc -std=c11 -pedantic-errors -E). Hand-resolved:
// #if 0 skips to #elifdef A (taken, since A is defined) and to #elifndef B
// (taken, since B is undefined); the two #error branches therefore apply in
// C23 terms, but in C11 mode the test carries no dg-error/dg-warning at all,
// i.e. the directives are simply not recognized as valid C11. SafeC has no
// preprocessor, so every directive resolves away by hand; nothing else
// remains, so the translation is empty and checks clean (as in
// ok_c23-elifdef-1.sc).
