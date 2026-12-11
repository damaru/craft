// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/19990413-1.c
// tags: portable needs-cpp
// c-note: FOO(x) is an empty macro, so `FOO(i = 4)` expands to nothing and
// the body is left with the stray `else;` token, which the C test expects
// to fail with "'else' without a previous 'if'". Hand-resolved: the macro
// is empty, so only `func` with an empty body survives; the `else;`
// artifact is a parse-error leftover with no SafeC form.
// compile-only test; no `// run:` lines.

fn func() {
}