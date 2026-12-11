// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/Wvariadic-3.c
// tags: portable needs-cpp c99
// c-note: dg-do compile with -std=iso9899:1999 -pedantic -Werror; the test
// c-note: checks (dg-error "variadic") that the GNU named-variadic form
// c-note: g(x,y...) is still diagnosed in C99 mode, while the C99 form
// c-note: f(x,...) is accepted. SafeC has no preprocessor, so #define
// c-note: f(x,...) and #define g(x,y...) are dropped, and the macros are
// c-note: never used. int not_empty; becomes a zero-initialized
// c-note: item-level var.
var not_empty: i32 = 0;
