// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr57698.c
// tags: portable c89 gcc-ext
// c-note: inline and __attribute__((always_inline)) are dropped.
type IsAcceptableThis = (i32) -> i32;
fn fn1(p1: IsAcceptableThis) -> i32 {
    p1(0);
    return 0;
}
fn fn2(a: i32) -> i32 {
    return 0;
}
fn fn3() -> void {
    fn1(fn2);
}
