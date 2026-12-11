// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/missing-header-1.c
// tags: portable needs-cpp
// skip: a dg-do compile test whose whole content is #include "nonexistent.h" (dg-message "nonexistent.h" / "terminated": a missing header is a fatal error) plus the declaration `foo bar;` which should receive no diagnostic and declares nothing translatable; SafeC has no preprocessor and no #include of a nonexistent header, so nothing remains.
