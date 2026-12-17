// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/stdarg-2.c
// tags: portable c89 needs-libc needs-cpp
// skip: test is dominated by va_arg traversal through va_list values in
// skip: globals, array elements and struct members; SafeC has no
// skip: variadic/va_arg equivalent and the argument variability is the
// skip: point of the test.
