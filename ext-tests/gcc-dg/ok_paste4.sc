// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/paste4.c
// tags: portable needs-cpp c99
// skip: a dg-do compile test whose only statement, double d = glue(1.0e, +1) with #define glue(x,y) x ## y, pastes 1.0e and +1 into the single token 1.0e+1 followed by a separate 1, which is checked only by a dg-error diagnostic (exponent/parse error); the pasted result is not a well-formed SafeC initializer, so nothing translatable remains.
