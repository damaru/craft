// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/complex-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __complex__ double becomes struct CxD (re, im); __real__/__imag__
// c-note: become fields and 1.0i fills im. xcexp works on a local copy y
// c-note: (the parameter would be immutable); the original imag part is
// c-note: saved in imv before re is overwritten, matching C evaluation.
struct CxD { re: f64, im: f64 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g0(x: f64) -> f64 {
    return 1.0;
}
fn g1(x: f64) -> f64 {
    return 0.0 - 1.0;
}
fn g2(x: f64) -> f64 {
    return 0.0;
}
fn xcexp(x: CxD) -> CxD {
    var y: CxD = x;
    var imv: f64 = y.im;
    var r: f64 = g0(y.re);
    y.re = r * g1(imv);
    y.im = r * g2(imv);
    return y;
}
fn main() -> i32 {
    var x: CxD = xcexp(CxD { re: 0.0, im: 1.0 });
    if (x.re != 0.0 - 1.0) {
        abort();
    }
    if (x.im != 0.0) {
        abort();
    }
    exit(0);
    return 0;
}
