// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr78610.c
// tags: portable c89
// skip: UB: ao /= 0 divides by zero whenever ao != 1 (the common
// skip: case); SafeC traps on division by zero.
