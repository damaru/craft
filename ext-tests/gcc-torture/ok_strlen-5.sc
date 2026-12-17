// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strlen-5.c
// tags: portable c99 needs-libc gcc-ext
// skip: strictly undefined behaviour: strlen on unterminated
// skip: [4]c_char subarrays relying on a NUL in a following
// skip: subobject (as the source comment states); no SafeC
// skip: equivalent preserves that out-of-subobject read.
