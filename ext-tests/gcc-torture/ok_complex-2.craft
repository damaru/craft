// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/complex-2.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __complex__ double becomes struct CxD (re, im); complex literals
// c-note: fill those fields and equality is componentwise. f works on a
// c-note: local copy x. Reading the ag global is inside unsafe.
struct CxD { re: f64, im: f64 }
var ag: CxD = CxD { re: 1.0, im: 1.0 };
var bg: CxD = CxD { re: 0.0 - 2.0, im: 2.0 };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(a: CxD, b: CxD) -> CxD {
    var x: CxD = a;
    x.re = x.re + b.re;
    x.im = x.im + b.im;
    return x;
}
fn main() -> i32 {
    var a: CxD = CxD { re: 0.0, im: 0.0 };
    var b: CxD = CxD { re: 0.0, im: 0.0 };
    var c: CxD = CxD { re: 0.0, im: 0.0 };
    unsafe {
        a = ag;
    }
    b = CxD { re: 0.0 - 2.0, im: 2.0 };
    c = f(a, b);
    if (a.re != 1.0 || a.im != 1.0) {
        abort();
    }
    if (b.re != 0.0 - 2.0 || b.im != 2.0) {
        abort();
    }
    if (c.re != 0.0 - 1.0 || c.im != 3.0) {
        abort();
    }
    exit(0);
    return 0;
}
