// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strlen-7.c
// tags: portable c99 needs-libc gcc-ext
// skip: dominated by __builtin_offsetof, __builtin_memcpy,
// skip: __builtin_strlen and __builtin_malloc, and by writes past
// skip: the flexible-array subobject of struct A through a pointer
// skip: to struct B (undefined in the source); no SafeC equivalent.
