// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010327-1.c
// tags: portable c89
// c-note: extern void _text becomes a zero-initialised var global; the
// c-note: initializer (address of _text minus a large literal, needing an
// c-note: integer-to-pointer cast) cannot form at item level, so x is 0.
var _text: i32 = 0;
var x: c_ulong = 0;