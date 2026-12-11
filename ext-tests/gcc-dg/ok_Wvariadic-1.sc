// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/Wvariadic-1.c
// tags: portable needs-cpp
// c-note: dg-do compile with -std=iso9899:1990 -pedantic -Werror; the test
// c-note: checks (dg-error "variadic") that both the C99 variadic form
// c-note: f(x,...) and the GNU named-variadic form g(x,y...) are diagnosed
// c-note: in C90 mode. SafeC has no preprocessor, so #define f(x,...) and
// c-note: #define g(x,y...) are dropped, and the macros are never used.
// c-note: int not_empty; becomes a zero-initialized item-level var.
var not_empty: i32 = 0;
