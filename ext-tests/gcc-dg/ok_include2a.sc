// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/include2a.c
// tags: portable needs-cpp
// skip: dg-do preprocess test whose whole content is the single line '#include "silly\""' plus dg-error expectations ("extra tokens", "silly", "missing", "terminated"); it checks only that backslash does not escape the terminating '"' of an include name. SafeC has no preprocessor or #include directive, so no translatable content remains.
