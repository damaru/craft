// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39614-5.c
// tags: portable c99
// skip: UB: the comma expression is (1 / 0, 1 / 0), division by
// skip: zero; SafeC traps on / 0.
