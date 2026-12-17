// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr79413.c
// tags: portable c89
// skip: UB: the array dimension is 1 / 0 (division by zero in the
// skip: VLA size int a[1 / 0]); SafeC traps on division by zero and
// skip: has no variable-length arrays.
