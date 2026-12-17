// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39614-2.c
// tags: portable c89
// skip: UB: the body is i = (1 / 0) / 0, division by zero; SafeC
// skip: traps on / 0.
