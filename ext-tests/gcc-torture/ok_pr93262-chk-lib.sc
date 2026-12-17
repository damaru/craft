// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/pr93262-chk-lib.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// skip: builtins harness library file that only includes
// skip: lib/chk.c, which implements the *_chk function family and
// skip: the __builtin_setjmp/__builtin_longjmp failure trap for
// skip: the GCC object-size-check harness; SafeC has no equivalent
// skip: and the file is not a standalone program.
