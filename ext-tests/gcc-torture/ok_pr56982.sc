// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr56982.c
// tags: portable c89 needs-libc gcc-ext
// skip: test is dominated by setjmp/longjmp control flow (f returns
// skip: through longjmp into setjmp with a saved jmp_buf); SafeC has
// skip: no setjmp/longjmp equivalent.
