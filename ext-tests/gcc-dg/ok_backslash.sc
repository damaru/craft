// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/backslash.c
// tags: portable needs-cpp
// c-note: dg-do compile (no directive in the C file); tests backslash-newline
// c-note: splicing inside #define continuations, with and without trailing
// c-note: whitespace on the continuation lines (the three dg-warnings
// c-note: "separated by space" for beta's space/tab/space+tab lines). SafeC
// c-note: has no preprocessor, so both function-like macros are resolved by
// c-note: hand: alpha(a,b,c) and beta(a,b,c) both expand to the token list
// c-note: a, b, c (a backslash-space-newline still splices in the C test,
// c-note: only with a warning), so alpha(1,2,3) is 1,2,3 and beta(4,5,6) is
// c-note: 4,5,6. The surviving content is the file-scope array initializer
// c-note: int x[] = {1,2,3,4,5,6}; as a var (item-level const arrays hit
// c-note: E601 HX_ARRAY).
var x: [6]i32 = [1, 2, 3, 4, 5, 6];
