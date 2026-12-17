// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39928-1.c
// tags: portable c89 gcc-ext
// skip: the __m128 vector type (__vector_size__(16), __may_alias__)
// skip: and the SSE intrinsics _mm_sub_ps/_mm_mul_ps are the whole
// skip: subject; SafeC has no vector types or SSE intrinsics.
