// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/hash1.c
// tags: portable needs-cpp
// skip: dg-do preprocess test for "#" inside an object-like macro body (FIXUP expands to .section ".fixup",#alloc,#execinstr); the only check is a dg-bogus scan of the preprocessed output for the "not followed by" # diagnostic, and SafeC has no preprocessor or assembler directives, so no translatable content remains.
