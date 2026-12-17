// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr78607.c
// tags: portable c89
// skip: UB: the cx / 0 division by zero is reached when mq is 0
// skip: (mq is uninitialised in C, so zero here); SafeC traps on
// skip: division by zero.
