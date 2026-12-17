// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43288.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((common)) is dropped (no SafeC spelling; the
// c-note: variable a is simply a zero-initialised var global).
var a: i32 = 0;
