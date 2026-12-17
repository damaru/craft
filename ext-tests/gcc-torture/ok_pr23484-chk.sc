// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/pr23484-chk.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: dominated by the GCC __builtin_object_size checking harness
// skip: (chk.h remaps memcpy/mempcpy/memmove/snprintf to
// skip: __builtin___*_chk), plus inline asm in main_test and the
// skip: lib/chk.c helpers; no SafeC equivalent for the builtin
// skip: object-size machinery.
