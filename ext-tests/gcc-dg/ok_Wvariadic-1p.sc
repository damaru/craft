// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/Wvariadic-1p.c
// tags: portable needs-cpp
// c-note: dg-do compile with -std=iso9899:1990 and #pragma GCC diagnostic
// c-note: error "-Wpedantic"; the test checks that pedantically diagnosing
// c-note: variadic macros is an error, including the GNU named-variadic
// c-note: form g(x,y...). SafeC has no preprocessor, so #define f(x,...)
// c-note: and #define g(x,y...) are dropped, the #pragma has no SafeC
// c-note: equivalent, and the macros are never used. int not_empty;
// c-note: becomes a zero-initialized item-level var.
var not_empty: i32 = 0;
