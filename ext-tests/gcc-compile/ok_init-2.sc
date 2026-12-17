// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/init-2.c
// tags: portable c89 gcc-ext
// c-note: the anonymous struct is named S; the old GCC colon designator
// c-note: e2: 0 becomes a struct literal field.
struct S { e1: i32, e2: i32 }
var v: S = S { e2: 0 };
