// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr111911-1.c
// tags: portable c89 gcc-ext
// skip: UB: both operands overflow (__INT_MAX__ + 1 cast to _Bool
// skip: gives 1, negated to 0) and the division is then 0 / 0.
