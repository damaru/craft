// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20230630-1.c
// tags: portable c89 needs-libc gcc-ext
// skip: test depends on the exact C bit-field allocation layout of
// skip: struct S (12-bit i followed by four 1-bit chars) and on reading
// skip: its first byte through a char*; SafeC structs have no C
// skip: bit-fields and no equivalent layout control.
