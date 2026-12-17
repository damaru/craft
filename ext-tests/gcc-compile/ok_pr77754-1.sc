// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr77754-1.c
// tags: portable c99 gcc-ext needs-cpp
// c-note: The array dimension fn3() is a run-time call size and is
// c-note: concretised to 1: SafeC array lengths must be compile-time
// c-note: constants. The dimension is never indexed in the test, only
// c-note: passed to fn4. The nested fn2 prototype is dropped (nested
// c-note: function declarations have no SafeC form and it is unused).
// c-note: fn3 and fn4 are extern C declarations.
extern "C" {
    fn fn3() -> i32;
    fn fn4(x: ptr [1]i32) -> void;
}
fn fn1() -> void {
    var a: [10][1]i32 = [[0], ..];
    fn4((&a[0]) as ptr [1]i32);
}
