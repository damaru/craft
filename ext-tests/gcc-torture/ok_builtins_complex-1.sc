// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/complex-1.c
// tags: portable c99 needs-libc gcc-ext
// skip: builtins harness test (main_test plus foo-lib.c) dominated
// skip: by __builtin_conj/__builtin_creal/__builtin_cimag and the
// skip: _Complex type, including link_error calls that only a
// skip: folding GCC builtin expansion can eliminate; SafeC has no
// skip: equivalent builtins.
