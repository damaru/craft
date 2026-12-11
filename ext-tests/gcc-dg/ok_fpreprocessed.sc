// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/fpreprocessed.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (-fpreprocessed) whose whole content, after the copyright comment, is the single bare token "foo" with no leading # line; the test only checks that -fpreprocessed backs up no token and does no further macro processing on an already-preprocessed file. SafeC has no preprocessor or -fpreprocessed mode, and a lone identifier token is not a declaration or statement, so no translatable content remains.
