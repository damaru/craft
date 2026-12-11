// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-mpar.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is eight #if lines with missing or extra parentheses ((1, 2 * (3 + 4, (2)), bare ), 4), bare (, ((2 + 3) + 5, ((2 + 3 + 5), each annotated dg-error for the "missing ')'"/"missing '('" diagnostic (with line:col); SafeC has no preprocessor and its checker reports those forms differently, so the diagnostics are the whole test and no translatable content remains.
