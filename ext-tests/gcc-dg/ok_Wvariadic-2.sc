// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/Wvariadic-2.c
// tags: portable needs-cpp
// c-note: dg-do compile with -std=iso9899:1990 -pedantic -Werror and
// c-note: -Wno-variadic-macros; the test checks (dg-bogus "variadic") that
// c-note: suppressing variadic macros means no diagnostic is issued for
// c-note: f(x,...) or the GNU named-variadic form g(x,y...). SafeC has no
// c-note: preprocessor, so #define f(x,...) and #define g(x,y...) are
// c-note: dropped, and the macros are never used. int not_empty; becomes a
// c-note: zero-initialized item-level var.
var not_empty: i32 = 0;
