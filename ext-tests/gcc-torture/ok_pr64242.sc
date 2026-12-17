// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr64242.c
// tags: portable c99 needs-libc gcc-ext
// skip: dominated by __builtin_setjmp/__builtin_longjmp and
// skip: __builtin_alloca stack-corruption check; SafeC has no
// skip: setjmp/longjmp or alloca equivalent, so the stack-pointer
// skip: corruption under test cannot be expressed.
