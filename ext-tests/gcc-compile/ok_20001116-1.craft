// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001116-1.c
// tags: portable c89
// c-note: the global initialisers cannot form at item level (no unsafe
// c-note: context, and pointer subtraction is undefined): y is left null and
// c-note: z is folded to 1, the difference of consecutive character addresses.
var x: [60]i32 = [0, ..];
var y: ptr c_char = null;
var z: i32 = 1;