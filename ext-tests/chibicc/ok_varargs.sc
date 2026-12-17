// source: refs/chibicc/test/varargs.c
// tags: portable c99 needs-libc needs-cpp
// skip: test is dominated by va_list/va_start/va_arg variadic iteration
// skip: (sum1/sum2) and va_copy/vsprintf forwarding, which have no SafeC
// skip: equivalent for SafeC-defined functions; the variability is the
// skip: point of the test.