// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011106-2.c
// tags: portable c89
// c-note: (c ? a : b).c has type char, so sizeof is 1 and the
// c-note: conditional array length folds to 1.
struct s {
    c: c_char
}
var a: s = s { c: 0 };
var b: s = s { c: 0 };
var c: i32 = 0;
var x: [1]c_char = [0];
