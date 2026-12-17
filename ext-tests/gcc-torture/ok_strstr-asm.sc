// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strstr-asm.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: GCC builtins harness test whose strstr declaration is
// skip: redirected to my_strstr with an asm label
// skip: (__asm(ASMNAME("my_strstr"))) and which calls
// skip: __builtin_strstr; the asm redirect has no SafeC equivalent.
