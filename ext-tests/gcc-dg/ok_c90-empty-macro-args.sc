// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c90-empty-macro-args.c
// tags: portable needs-cpp
// c-note: dg-do compile -std=c89 -pedantic; the test checks cpplib warnings
// for empty macro arguments (undefined in C89). SafeC has no
// preprocessor, so the macros are resolved by hand: f(p(),p()) expands
// (empty middle argument to f2) to "p(); ; p();", f2(p(),,p()) likewise,
// f3() expands to nothing, and g() expands to p(). The three
// "empty macro arguments are undefined" dg-warnings have no SafeC
// counterpart; the surviving calls are kept in order.
fn p() -> void {
    return;
}
fn foo() -> void {
    p();
    p();
    p();
    p();
    return;
}
fn main() -> i32 {
    return 0;
}
