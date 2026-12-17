// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/uabs-3.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: builtins harness test dominated by __builtin_uabs/
// skip: __builtin_ulabs/__builtin_ullabs/__builtin_umaxabs constant
// skip: folding: every constant-argument call must be folded away by
// skip: the builtin, otherwise it reaches link_error (only eliminable
// skip: by GCC builtin expansion); SafeC has no equivalent builtins.
