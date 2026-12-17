// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/uabs-2.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// skip: builtins harness test dominated by GCC builtin uabs/ulabs/
// skip: ullabs/umaxabs constant folding: every constant-argument call
// skip: must be folded away by the builtin, otherwise it reaches
// skip: link_error (only eliminable by GCC builtin expansion); SafeC
// skip: has no equivalent builtins.
