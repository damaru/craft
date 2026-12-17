// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/pr93262-chk.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// skip: GCC builtins object-size-check harness case: it depends
// skip: on chk.h macro-expanding memcpy/memset to
// skip: __builtin___memcpy_chk/__builtin___memset_chk with
// skip: __builtin_object_size, on __builtin_setjmp trapping, and
// skip: on inline asm; the harness links lib/chk.c helpers that
// skip: SafeC cannot provide.
