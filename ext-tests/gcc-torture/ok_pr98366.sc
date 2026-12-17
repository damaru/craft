// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr98366.c
// tags: portable c89 needs-libc gcc-ext
// skip: depends on C bit-field layout (fields c:7, d:8, e:17) compared with __builtin_memcmp over sizeof(S) against a compound literal; SafeC structs have no bit-fields, layout control, or sizeof-based byte comparison of bit-fields.
