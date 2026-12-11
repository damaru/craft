// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c99-empty-macro-args.c
// tags: portable needs-cpp c99
// c-note: dg-do compile -std=c99 -pedantic; the test exercises empty
// c-note: macro arguments: f expands to f2(a,,b), f2(a,b,c) expands to
// c-note: "a; b; c;", f3(a) expands to a, and g() expands to p(). In
// c-note: foo, "f(p(),p())" becomes "p(); ; p();", "f2(p(),,p())" is
// c-note: the same, "f3()" becomes an empty statement, and "g()" is
// c-note: "p()". SafeC has no preprocessor, so all four macros are
// c-note: expanded by hand below: foo calls p() three times (the empty
// c-note: statements drop out). p itself stays a plain fn.
fn p() -> void {
    return;
}
fn foo() -> void {
    p();
    ;
    p();
    p();
    ;
    p();
    ;
    p();
    return;
}
fn main() -> i32 {
    return 0;
}
