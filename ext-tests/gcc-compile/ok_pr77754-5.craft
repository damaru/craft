// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr77754-5.c
// tags: portable c99 gcc-ext needs-cpp
// c-note: The array dimension fn3() is concretised to 1 as in the -1
// c-note: variant. The nested fn2 prototype is dropped. fn4 is the
// c-note: single definition (the earlier prototype is dropped because
// c-note: forward declarations are rejected), ordered before fn1.
extern "C" {
    fn fn3() -> i32;
}
fn fn4(x: ptr [1]i32) -> void {
}
fn fn1() -> void {
    var a: [10][1]i32 = [[0], ..];
    fn4((&a[0]) as ptr [1]i32);
}
