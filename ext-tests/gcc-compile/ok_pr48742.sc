// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48742.c
// tags: portable c89
// skip: UB: foo returns 1 / 0 and bar computes 2 % 0 (the inner
// skip: 3 >> 1 > 5 / 6 == 3 is 0); constant division/modulo by
// skip: zero is rejected by safec check (E300) and traps at run
// skip: time, so no passing translation exists.
