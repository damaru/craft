// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/if-cexp.c
// tags: portable needs-cpp
// skip: dg-do preprocess test for the ?: operator in #if lines; all three directives carry dg-error diagnostics ("OK" nested ? : lines and the bare ':' without '?' line), i.e. the test expects cpp to reject them, and SafeC has no preprocessor and its checker rejects those forms for unrelated reasons, so no translatable content remains.
