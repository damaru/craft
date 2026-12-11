// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/null-drctv.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (traditional cpp) whose whole content is a null directive (a lone # line) followed by #error OK; the test only checks that the null directive does not swallow the following line, so the expected dg-error fires. SafeC has no preprocessor, and hand-resolving the null directive and the #error leaves no translatable content.
