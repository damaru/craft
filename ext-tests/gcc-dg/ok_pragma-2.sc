// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pragma-2.c
// tags: portable needs-cpp c99
// skip: a dg-do compile test (-dD) checking that the preprocessor inserts no redundant newlines after #pragma/#include/#define/#undef, whose only code is an undeclared `error` identifier checked by dg-error/dg-message diagnostics; SafeC has no preprocessor or #pragma, and the diagnostics are the whole test, so nothing translatable remains.
