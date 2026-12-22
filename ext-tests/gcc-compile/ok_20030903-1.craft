// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030903-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __complex__ double becomes a struct pair complex_d
// c-note: (re, im); the GNU statement expressions building
// c-note: constants become struct literals (__real__/__imag__
// c-note: assignments become re/im fields); the int 0 complex
// c-note: argument becomes a zero struct; minus_zero is a var
// c-note: global read in unsafe.
struct complex_d {
    re: f64,
    im: f64
}
var minus_zero: f64 = 0.0;
extern "C" {
    fn check_complex(a: complex_d, b: complex_d, c: complex_d, d: i32) -> void;
    fn check_float(a: f64, b: f64, c: f64, d: i32) -> void;
    fn conj(z: complex_d) -> complex_d;
    fn carg(z: complex_d) -> f64;
}
fn conj_test() -> void {
    var mz: f64 = 0.0;
    unsafe {
        mz = minus_zero;
    }
    var z1: complex_d = complex_d { re: 0.0, im: 0.0 };
    var z2: complex_d = complex_d { re: 0.0, im: mz };
    var z0: complex_d = complex_d { re: 0.0, im: 0.0 };
    check_complex(conj(z1), conj(z2), z0, 0);
}
fn carg_test() -> void {
    var zc: complex_d = complex_d { re: 2.0, im: 0.0 };
    check_float(carg(zc), 0.0, 0.0, 0);
}
