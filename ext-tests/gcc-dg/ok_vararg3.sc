// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/vararg3.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=c99) whose whole content is "#define f(...) , ## __VA_ARGS__" plus "#if 2 f() 3" / "#endif" with an empty body; the expansion ", " makes the #if a comma expression (2,3, true) so no "missing binary operator" diagnostic fires (dg-bogus). SafeC has no preprocessor, macros, ## pasting or comma operator in #if, and hand-expansion leaves no declarations or statements, so no translatable SafeC content remains.
