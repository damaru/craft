// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/attr-complex-method-2.c
// tags: portable c99 gcc-ext
// skip: #pragma GCC optimize "-fno-cx-limited-range" selects the
// skip: __divdc3/__divsc3 library-call method for _Complex division and
// skip: the dg-final tree-dump scan is the observable point; SafeC has
// skip: no such pragma or complex-division codegen selection.
