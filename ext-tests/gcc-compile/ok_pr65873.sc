// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65873.c
// tags: portable c99 gcc-ext needs-libc
// skip: the file defines an extern inline memcpy built on
// skip: __builtin___memcpy_chk and __builtin_object_size and marks
// skip: bar with __attribute__((optimize)); those builtins and the
// skip: optimize attribute have no SafeC equivalent.
