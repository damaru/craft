// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr93945.c
// tags: portable c89 needs-libc gcc-ext
// skip: reads bit-fields c (13-bit) and d (11-bit) of union member e after __builtin_memset fills the union bytes with 0xf4, with asm volatile barriers between reads; SafeC has no C bit-field layout or inline asm.
