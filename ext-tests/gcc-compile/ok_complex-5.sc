// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/complex-5.c
// tags: portable c99 gcc-ext
// c-note: __complex__ int becomes the cx_int struct pair. A complex
// c-note: value compares unequal to 0 when either part is nonzero
// c-note: (and equal when both are zero); the bool result returns as
// c-note: i32 1/0.
struct cx_int {
    re: i32,
    im: i32
}
fn foo(z0: cx_int, z1: cx_int) -> i32 {
    var r: bool = (z0.re != 0) || (z0.im != 0) || (z1.re != 0) || (z1.im != 0);
    return r as i32;
}
fn foo1(z0: cx_int, z1: cx_int) -> i32 {
    var r: bool = (z0.re == 0) && (z0.im == 0) && (z1.re == 0) && (z1.im == 0);
    return r as i32;
}
