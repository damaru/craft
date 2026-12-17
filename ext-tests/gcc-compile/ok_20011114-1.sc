// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011114-1.c
// tags: portable c89
// c-note: extern void _text becomes a zero-initialised var global; the
// c-note: initializer (address of _text minus a large literal) cannot
// c-note: form at item level, so x is 0. __SIZE_TYPE__ is usize.
var _text: i32 = 0;
var x: usize = 0;
