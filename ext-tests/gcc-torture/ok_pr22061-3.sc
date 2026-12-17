// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22061-3.c
// tags: portable c99 needs-libc
// skip: dominated by a nested function foo(char a[2][++N]) inside bar: the
// skip: VLA bound increments N on each call and sizeof(a[0]) is checked;
// skip: SafeC has no nested functions or VLA parameters.
