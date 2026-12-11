// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/backslash2.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test whose whole content is the token pair "foo bar" written over two lines with a trailing backslash-space splice (dg-warning "separated by space") plus a commented-out copy (dg-bogus); the spliced tokens are not a declaration or statement, so no translatable SafeC content remains.
