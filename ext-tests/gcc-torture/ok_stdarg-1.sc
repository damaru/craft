// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/stdarg-1.c
// tags: portable c89 needs-libc needs-cpp
// skip: test is dominated by va_arg traversal with va_list copying to a
// skip: global (va_copy), a va_list* global pointing at a caller's ap, and
// skip: long double va_arg; SafeC has no variadic/va_arg equivalent and
// skip: the argument variability is the point of the test.
