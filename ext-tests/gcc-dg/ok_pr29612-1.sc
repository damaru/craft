// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr29612-1.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do compile test whose content is three functions returning the multi-character constant 'ab', separated by #line markers; the test only checks that the "multi-character" dg-warning is reported for foo/baz but suppressed in the system header bar. SafeC has no #line markers and its checker rejects multi-character literals (E100), so the diagnostic is the whole test and no translatable content remains.
