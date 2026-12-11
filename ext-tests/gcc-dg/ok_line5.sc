// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line5.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-fpreprocessed) whose whole content, after the copyright comment, is the single indented line marker ' # 1 "foo.c"'; the test only checks that cpplib does not segfault backing up two tokens over the number and the invalid-directive recognition in preprocessed input. SafeC has no preprocessor, no #line directive and no -fpreprocessed mode, so no translatable content remains.
