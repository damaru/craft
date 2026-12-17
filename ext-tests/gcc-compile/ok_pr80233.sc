// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr80233.c
// tags: portable c89
// skip: UB: it /= 0 divides by zero when xg is 0 and the ternary
// skip: divides xg by o9 (which is 0 on this path); SafeC traps on
// skip: division by zero.
