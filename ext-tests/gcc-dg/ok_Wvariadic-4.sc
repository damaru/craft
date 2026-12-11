// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/Wvariadic-4.c
// tags: portable needs-cpp c99
// c-note: dg-do compile with -std=iso9899:1999 -pedantic -Werror
// c-note: -Wno-variadic-macros; the C99 form f(x,...) and the GNU
// c-note: named-variadic form g(x,y...) are both accepted because
// c-note: variadic macros are explicitly not diagnosed here (contrast
// c-note: Wvariadic-3.c, where g(x,y...) is a dg-error). SafeC has no
// c-note: preprocessor, so #define f(x,...) and #define g(x,y...) are
// c-note: dropped, and the macros are never used. int not_empty;
// c-note: becomes a zero-initialized item-level var.
var not_empty: i32 = 0;
