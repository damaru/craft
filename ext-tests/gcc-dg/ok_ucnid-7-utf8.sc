// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-7-utf8.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; source contains an invalid UTF-8 byte (0xCF) which GCC lexes as a stray token that disappears in preprocessing. Macros #define a b( / #define b(x) q resolved by hand: int a<0xCF>); expands past the stray byte to q, kept as a zero-initialised var.
var q: i32 = 0;
