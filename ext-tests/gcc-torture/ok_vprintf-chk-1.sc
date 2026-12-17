// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/vprintf-chk-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// skip: variadic inner() forwards a va_list to __vprintf_chk (fortify
// skip: builtin optimisation under test); SafeC functions cannot be
// skip: variadic, va_list forwarding and the _chk builtin have no
// skip: equivalent.
