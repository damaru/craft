// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pragma-1.c
// tags: portable needs-cpp c99
// skip: a dg-do compile test whose only content is "#pragma unknown" followed by a block using the undeclared identifier `error`, checked only by dg-error "undeclared" and dg-message "function it appears in" diagnostics; SafeC has no preprocessor and no #pragma, and the diagnostic is the whole test, so nothing translatable remains.
