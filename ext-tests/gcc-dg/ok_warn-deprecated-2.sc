// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/warn-deprecated-2.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=gnu99 -Werror=deprecated) whose whole content is "#assert x(x)" and "#if #x(x)" / "#endif" with an empty body, checked only by dg-error diagnostics that #assert and assertions are deprecated GCC extensions; SafeC has no preprocessor, #assert or #if # forms, and there are no declarations or statements, so no translatable SafeC content remains.
