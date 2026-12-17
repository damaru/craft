// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22061-2.c
// tags: portable c99 needs-libc
// skip: the whole test is a C99 VLA parameter declarator char a[2][(*x)++]
// skip: whose bound has a side effect; SafeC has no VLA parameters.
