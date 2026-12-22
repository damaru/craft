// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr77754-3.c
// tags: portable c99 gcc-ext needs-cpp
// c-note: The dg-require-effective-target indirect_calls line is
// c-note: dropped. The array dimension fn3() is concretised to 1 as
// c-note: in the -1 variant. The typedef fn6 becomes a type alias for
// c-note: the function type. fn7 is a pointer to a pointer to fn6.
// c-note: The double call through fn7 is inside unsafe.
extern "C" {
    fn fn3() -> i32;
}
type fn6 = (ptr [1]i32) -> void;
var fn7: ptr ptr fn6 = null;
fn fn1() -> void {
    var a: [10][1]i32 = [[0], ..];
    unsafe {
        (**fn7)((&a[0]) as ptr [1]i32);
    }
}
