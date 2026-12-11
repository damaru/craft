// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/funlike-4.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run (traditional cpp); #define f(x) x becomes a plain
// c-note: identity fn. Hand-expanded preprocessor lines (SafeC has no
// c-note: preprocessor): "#if f(1) == f (1)" is 1 == 1 (the /**/
// c-note: comment between f and '(' does not stop the funlike
// c-note: invocation), true, so int x; is kept; the f (0) call split
// c-note: by comments and newlines likewise still invokes f, so
// c-note: if (f(0)) is if (0), false, and abort() is not called.
// c-note: C's if (f(0)) becomes if (f(0) != 0); abort() is declared
// c-note: extern "C".
extern "C" {
    fn abort() -> void;
}
fn f(x: i32) -> i32 {
    return x;
}
fn main() -> i32 {
    var x: i32 = 0;
    x = 0;
    if (f(0) != 0) {
        abort();
    }
    return 0;
}
