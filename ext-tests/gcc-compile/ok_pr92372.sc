// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr92372.c
// tags: portable c89 gcc-ext
// c-note: the __attribute__((flatten)) annotations are dropped
// c-note: (an optimisation hint with no SafeC equivalent); the
// c-note: undefined callees become extern "C" declarations.
extern "C" {
    fn fn2(p1: i32) -> i32;
    fn fn3(p1: i32) -> i32;
}
fn fn1(p1: i32) -> i32 {
    var a: i32 = fn2(p1);
    return fn3(a);
}
fn fn4(p1: i32) -> i32 {
    var j: i32 = fn2(p1);
    return fn3(j);
}
