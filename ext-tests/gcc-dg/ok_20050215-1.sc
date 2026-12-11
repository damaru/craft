// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20050215-1.c
// tags: portable needs-cpp
// c-note: dg-do compile -g3; memory-corruption regression in macro processing
// c-note: (PR preprocessor/19077). The multi-line macro
// c-note: #define FOO(a,b,c,d,e) a b c d e "<long string>" "<long string>" "<long string>"
// c-note: is defined but never invoked, and SafeC has no preprocessor/macros,
// c-note: so it has no counterpart. Surviving content is "int i;", an
// c-note: uninitialized C int, translated as var i: i32 = 0.
var i: i32 = 0;
