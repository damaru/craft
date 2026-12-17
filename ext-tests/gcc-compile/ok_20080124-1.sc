// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080124-1.c
// tags: portable c89 gcc-ext needs-libc
// skip: variadic forwarding of a va_list to foo(x, ap) has no SafeC
// skip: equivalent for SafeC-defined or extern functions (va_list
// skip: itself cannot be named); the switch fall-through is built
// skip: around calls that forward the caller's va_list.
