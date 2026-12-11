// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/multiline-2.c
// tags: portable needs-cpp
// skip: a dg-do compile test whose whole content is the single declaration const char *p = "line 1<newline>" ""; checking only the dg-error "missing term" diagnostics for the multi-line string; SafeC strings cannot span lines and the diagnostic is the whole test, so no translatable content remains.
