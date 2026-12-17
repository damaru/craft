// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr77754-6.c
// tags: portable c99 gcc-ext needs-cpp
// c-note: All three fn3() array dimensions and the struct member
// c-note: dimension fn3() are concretised to 1: they are run-time
// c-note: call results and SafeC array lengths must be compile-time
// c-note: constants. The struct defined in the fn4 parameter list is
// c-note: named S6 and moved to file scope (local type definitions
// c-note: are rejected). fn4 is an extern C declaration. The 0 passed
// c-note: for the struct pointer is a typed null local.
extern "C" {
    fn fn3() -> i32;
}
struct S6 {
    a: [1]i32
}
extern "C" {
    fn fn4(x: ptr [1][1][1]i32, y: ptr S6) -> void;
}
fn fn1() -> void {
    var a: [10][1][1][1]i32 = [[[[0]]], ..];
    var np: ptr S6 = null;
    fn4((&a[0]) as ptr [1][1][1]i32, np);
}
