// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr93348-1.c
// tags: portable c89
// skip: UB: the whole test is (long int)(1 / 0), division by
// skip: zero; SafeC traps division by zero rather than
// skip: evaluating it.
