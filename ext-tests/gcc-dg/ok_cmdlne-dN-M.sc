// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dN-M.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -dN -M; "#define foo bar" and
// c-note: "#define funlike(like) fun like" are never invoked; -dN -M
// c-note: prints just the Makefile rule with dependencies, checked by
// c-note: scan-file-not for "#define foo" and for "variable" plus a scan
// c-note: for the rule line. SafeC has no preprocessor or
// c-note: Makefile-rule output, so the macro definitions drop; the
// c-note: real declaration "int variable;" is kept, zero-initialised.
// c-note: The C file is compile-only (no main originally), so none is
// c-note: added.
var variable: i32 = 0;
