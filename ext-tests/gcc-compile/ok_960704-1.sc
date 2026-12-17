// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/960704-1.c
// tags: portable c89
// c-note: the bodiless prototype struct A f() becomes an extern
// c-note: declaration (SafeC rejects forward prototypes). main falls
// c-note: off the end in C; a return 0 is added.
struct A {
    d: f64
}
extern "C" {
    fn f() -> A;
}
fn main() -> i32 {
    var a: A = f();
    return 0;
}
