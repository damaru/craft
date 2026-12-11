// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/gnu11-elifdef-2.c
// tags: portable needs-cpp gnu11
// c-note: dg-do preprocess -std=gnu11: erroneous #elifdef/#elifndef
// c-note: usages only (#elifdef without #if, #elifdef after #else,
// c-note: trailing tokens, missing or non-identifier macro name).
// c-note: SafeC has no preprocessor and no diagnostics channel for
// c-note: these, so every directive resolves away by hand; nothing
// c-note: remains, so the translation is empty and checks clean.
