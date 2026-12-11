// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr28709.c
// tags: portable needs-cpp needs-libc c99
// skip: a dg-do compile test whose whole content is "#define foo - ## >>" and its use "foo;", checked only by dg-error diagnostics for the invalid pasting (expected identifier pasting '-'); SafeC has no preprocessor and no token pasting, and the pasted result is not well-formed, so no translatable content remains.
