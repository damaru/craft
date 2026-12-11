// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-5.c
// tags: portable needs-cpp
// skip: dg-do preprocess regression test for "#ifdef 0"/"#ifndef 0" not crashing; the whole content is those two directives annotated dg-error ("macro names"), and SafeC has no preprocessor or macro-name validation, so no translatable content remains.
