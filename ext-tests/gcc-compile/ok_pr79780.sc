// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr79780.c
// tags: portable c89
// skip: UB: the tail statement t3 /= 0 divides by zero on the
// skip: fall-through path; SafeC traps on division by zero.
