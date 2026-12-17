// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-trap-1.c
// tags: portable c99 needs-libc gcc-ext
// skip: test is undefined behaviour from va_arg with a float type
// skip: (a type that can never be passed through ...) via *foo() in a
// skip: variadic function; SafeC has no variadic/va_arg equivalent.
