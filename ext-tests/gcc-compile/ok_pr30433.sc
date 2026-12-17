// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr30433.c
// tags: portable c99 gcc-ext
// c-note: (_Complex float)(0.5) is the pair (0.5, 0); comparing
// c-note: it to 0.5 is 1, spelled as the literal initializer.
var f: i32 = 1;
