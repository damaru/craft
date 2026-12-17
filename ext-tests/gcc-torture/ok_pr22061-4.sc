// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22061-4.c
// tags: portable c99 needs-libc
// skip: dominated by a nested function foo(int a[2][N++]) and C99 VLA locals
// skip: int a[2][N]/b[2][N] whose sizeof values and N increments are checked;
// skip: SafeC has no nested functions or VLAs.
