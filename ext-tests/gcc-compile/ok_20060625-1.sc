// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060625-1.c
// tags: portable c99 gcc-ext
// c-note: _Complex float is represented as a struct pair
// c-note: (re, im) since only addition assignment is used;
// c-note: __FLT_MAX__ is folded to its decimal exponent form.
struct cplx_f {
    re: f32,
    im: f32
}
var b: cplx_f = cplx_f { re: 0.0, im: 0.0 };
fn foo() -> void {
    var fltmax: f32 = 3.4028235e38 as f32;
    var a: cplx_f = cplx_f { re: fltmax, im: 0.0 };
    unsafe {
        b = cplx_f { re: fltmax + a.re, im: a.im };
    }
}
