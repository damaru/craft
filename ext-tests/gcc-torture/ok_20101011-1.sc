// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20101011-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: relies on integer division by zero trapping with SIGFPE (the
// skip: DO_TEST=1 path installs a signal handler); division by zero is UB
// skip: in C and SafeC has no signal-handler equivalent for it.
