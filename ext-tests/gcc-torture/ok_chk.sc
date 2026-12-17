// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/lib/chk.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// skip: builtins/lib harness helper implementing the *_chk family:
// skip: it uses __builtin_longjmp, va_arg through vsprintf-family
// skip: wrappers, and checks that only the GCC _chk builtin
// skip: expansion can satisfy; SafeC has no equivalent.
