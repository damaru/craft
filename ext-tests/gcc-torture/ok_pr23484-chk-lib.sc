// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/pr23484-chk-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: this file only includes builtins/lib/chk.c, the GCC
// skip: object-size-check harness (__builtin_object_size via chk.h,
// skip: __memcpy_chk/__snprintf_chk and friends, __builtin_longjmp,
// skip: va_list vsprintf forwarding); it has no standalone SafeC
// skip: equivalent and is linked by the GCC builtins harness.
