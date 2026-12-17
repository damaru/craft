// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20210505-1.c
// tags: portable c99 needs-libc gcc-ext
// skip: test is dominated by setjmp/longjmp with an opaque jmp_buf from
// skip: <setjmp.h> and a non-local jump out of a function-pointer call
// skip: (dg-require-effective-target indirect_jumps); SafeC has no
// skip: equivalent for setjmp.h/jmp_buf/longjmp.
