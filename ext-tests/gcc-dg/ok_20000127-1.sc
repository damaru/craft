// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000127-1.c
// tags: portable needs-cpp
// c-note: a dg-do compile regression for a preprocessor core dump. The
// macro foo(bar) expands to bar, invoked as foo(2) with a 126-line block
// comment spanning the argument; the comment vanishes in translation unit
// 1, so the invocation is just 2 and the surviving content is int x = 2;.
// SafeC has no preprocessor, so #define foo(bar) bar is resolved by hand
// and the initializer is written directly; x is never re-assigned, so it
// is const. The C file has no main, so none is added.
const x: i32 = 2;