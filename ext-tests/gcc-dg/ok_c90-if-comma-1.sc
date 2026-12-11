// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c90-if-comma-1.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-std=iso9899:1990 -pedantic-errors) whose whole content is "#if (1, 2)" and "#if 1 || (1, 2)" with empty bodies, checking only the cpp "comma" errors (evaluated and unevaluated comma in #if constant expressions); SafeC has no preprocessor and no such diagnostic, and nothing outside the conditionals remains, so there is no translatable content.
