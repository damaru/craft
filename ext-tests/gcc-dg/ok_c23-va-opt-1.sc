// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c23-va-opt-1.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-std=c23 -pedantic-errors) whose whole content is two macro definitions using __VA_OPT__ and __VA_ARGS__ (CALL and M) plus bare invocations CALL(a), CALL(b,1) and M(x); SafeC has no preprocessor, macros, or __VA_OPT__/__VA_ARGS__, and hand-expansion leaves only bare tokens with no declarations, statements, or translatable content.
