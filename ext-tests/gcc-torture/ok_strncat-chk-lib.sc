// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strncat-chk-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: GCC builtins harness library file: only includes lib/chk.c
// skip: (fortify __strncat_chk helpers with chk_calls,
// skip: __builtin_longjmp and va_list vsprintf forwarding), linked
// skip: by the GCC harness under -D_FORTIFY_SOURCE; no SafeC
// skip: equivalent.
