// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/missing-sysheader-MMD.c
// tags: portable needs-cpp
// skip: a dg-do compile -MMD test whose whole content is #include <nonexistent.h> (dg-message "nonexistent.h" / "terminated": a missing system header is fatal even with -MMD dependency generation) plus the declaration `foo bar;` which should receive no diagnostic and declares nothing translatable; SafeC has no preprocessor and no #include of a nonexistent header, so nothing remains.
