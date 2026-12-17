// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/user-printf.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: dominated by variadic forwarding: user_print is a SafeC-less
// skip: variadic wrapper forwarding its va_list to vfprintf(stdout,
// skip: ...) under a format(printf) attribute, reopening stdout via
// skip: freopen; SafeC-defined variadic fns and va_list forwarding
// skip: to vfprintf have no equivalent.
