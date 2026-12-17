// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/attr-complex-method.c
// tags: portable c99 gcc-ext
// skip: #pragma GCC optimize "-fcx-limited-range" selects the inlined
// skip: method for _Complex division instead of __divdc3/__divsc3 and
// skip: the dg-final tree-dump scan is the observable point; SafeC has
// skip: no such pragma or complex-division codegen selection.
