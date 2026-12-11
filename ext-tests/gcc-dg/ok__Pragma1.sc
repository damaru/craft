// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/_Pragma1.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test of the _Pragma operator whose whole content is #pragma GCC poison / _Pragma("GCC poison ...") directives and dg-error "poisoned" checks for the bare identifiers p1..p8; SafeC has no preprocessor, no _Pragma and no poisoned identifiers, so nothing translatable remains.
