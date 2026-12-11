// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line7.c
// tags: portable c99 needs-cpp
// skip: a dg-do preprocess test (-std=c99 -pedantic-errors, PR 39647) whose whole content is #line directives (with macro expansion of EMPTY_OBJ/EMPTY_FUNC and '#define A 12 "line7.c"'), checked only by dg-error diagnostics ("unexpected end of file", "is not a positive integer", "is not a valid filename", "extra tokens at end"); SafeC has no preprocessor, no #line directive and no macro expansion, so no translatable content remains.
