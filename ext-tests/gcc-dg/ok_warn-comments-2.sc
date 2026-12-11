// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/warn-comments-2.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=gnu99 -Werror=comments) whose whole content is a /* /* */ comment opener and a //-line spliced onto a second // line, checked only by dg-error diagnostics for "/* within comment" and "multi-line comment"; SafeC has no preprocessor and no such diagnostics, and there are no declarations or statements, so no translatable SafeC content remains.
