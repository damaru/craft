// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr36320.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do preprocess test whose content is "int z;" plus "#if 1 / #elif <empty> / #endif", checked only by a dg-bogus expecting no "with no expression" diagnostic for the empty #elif; SafeC has no preprocessor and no #if/#elif, and hand-resolving the group leaves only the unused z declaration, so no translatable content remains.
