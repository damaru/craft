// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr77754-2.c
// tags: portable c99 gcc-ext needs-cpp
// c-note: The dg-require-effective-target indirect_calls line is
// c-note: dropped. The array dimension fn3() is concretised to 1 as
// c-note: in the -1 variant. fn5 keeps its C type shape: a pointer to
// c-note: a pointer to a function taking ptr [1]i32. The double call
// c-note: through fn5 is inside unsafe.
extern "C" {
    fn fn3() -> i32;
}
var fn5: ptr ptr ((ptr [1]i32) -> void) = null;
fn fn1() -> void {
    var a: [10][1]i32 = [[0], ..];
    unsafe {
        (**fn5)((&a[0]) as ptr [1]i32);
    }
}
