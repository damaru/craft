// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010510-1.c
// tags: portable c89 needs-cpp gcc-ext
// c-note: the #ident directive is dropped (no SafeC equivalent and no
// c-note: semantic effect); typedef char* ident is a type alias.
type ident = ptr c_char;
var i: ident = null;