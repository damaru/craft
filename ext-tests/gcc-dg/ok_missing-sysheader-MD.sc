// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/missing-sysheader-MD.c
// tags: portable needs-cpp
// skip: a dg-do compile -MD test whose whole content is #include <nonexistent.h> (dg-message "nonexistent.h" / "terminated": a missing system header is fatal even with -MD dependency generation) plus the declaration `foo bar;` which should receive no diagnostic and declares nothing translatable; SafeC has no preprocessor and no #include of a nonexistent header, so nothing remains.
