// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/stdarg-3.c
// tags: portable c99 needs-libc needs-cpp
// skip: test is dominated by va_arg traversal fetching long/double and
// skip: whole struct values (struct S1/S2) from variadic calls; SafeC has
// skip: no variadic/va_arg equivalent and the argument variability is
// skip: the point of the test.
