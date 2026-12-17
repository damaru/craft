// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46534.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: the subject is the 20,000,000-character string literal S7
// skip: built by the S1..S7 macros (the dg-error is "size of string
// skip: literal is too large" on 32-bit targets); embedding a
// skip: twenty-megabyte literal is not a translatable program shape
// skip: in this corpus, and SafeC has no string concatenation to
// skip: build it from the small pieces.
