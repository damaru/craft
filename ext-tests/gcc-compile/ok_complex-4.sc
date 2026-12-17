// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/complex-4.c
// tags: portable c99 gcc-ext
// c-note: double _Complex becomes the cx_double struct pair.
// c-note: __real__ Res = __imag__ Res = 0.0 sets both parts to 0.0,
// c-note: sequenced as two assignments.
struct cx_double {
    re: f64,
    im: f64
}
fn f() -> void {
    var Res: cx_double = cx_double { re: 0.0, im: 0.0 };
    Res.im = 0.0;
    Res.re = 0.0;
}
