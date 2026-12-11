// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/warn-multichar.c
// tags: portable needs-cpp c99
// skip: a dg-do preprocess test (-std=gnu99 -Wmultichar) whose whole content is "#if 'ab'" / "#endif" with an empty body, checked only by the dg-warning "multi-character character constant" diagnostic; SafeC has no preprocessor, no #if and its checker rejects multi-character literals (E100) for unrelated reasons, and the group resolves by hand to nothing with no declarations or statements, so no translatable SafeC content remains.
