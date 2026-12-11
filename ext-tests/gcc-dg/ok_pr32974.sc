// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr32974.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do compile test whose content is '#pragma GCC dependency "pr32974.c" extra tokens are ok' plus "int x;"; the test only checks that cpp does not warn about the extra tokens after the dependency pragma. SafeC has no preprocessor and no #pragma, and hand-resolving the pragma leaves only the unused x declaration, so no translatable content remains.
