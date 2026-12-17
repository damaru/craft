// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr77754-4.c
// tags: portable c99 gcc-ext needs-cpp
// c-note: The dg-require-effective-target indirect_calls line is
// c-note: dropped. The array dimension fn3() is concretised to 1 as
// c-note: in the -1 variant. The typedef fn6 becomes a type alias.
// c-note: The fn9 function-pointer field needs an explicit null
// c-note: initializer (TI-57). All three call forms are inside unsafe
// c-note: because s is a var global.
extern "C" {
    fn fn3() -> i32;
}
type fn6 = (ptr [1]i32) -> void;
struct S {
    fn7: ptr ptr fn6,
    fn8: ptr fn6,
    fn9: fn6
}
var s: S = S { fn7: null, fn8: null, fn9: null };
fn fn1() -> void {
    var a: [10][1]i32 = [[0], ..];
    unsafe {
        (**s.fn7)((&a[0]) as ptr [1]i32);
        (*s.fn8)((&a[0]) as ptr [1]i32);
        s.fn9((&a[0]) as ptr [1]i32);
    }
}
