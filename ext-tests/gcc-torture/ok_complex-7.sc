// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/complex-7.c
// tags: portable c99 needs-libc gcc-ext
// c-note: _Complex types become struct pairs (re, im); long double maps to
// c-note: f64; complex literals fill the fields. The noinline attributes
// c-note: are dropped and volatile is dropped (no SafeC volatile). The
// c-note: volatile globals are copied into locals in main inside unsafe
// c-note: and each check_* compares componentwise against the globals
// c-note: read inside unsafe.
struct CxF { re: f32, im: f32 }
struct CxD { re: f64, im: f64 }
struct CxL { re: f64, im: f64 }
var f1: CxF = CxF { re: 1.1 as f32, im: 2.2 as f32 };
var f2: CxF = CxF { re: 3.3 as f32, im: 4.4 as f32 };
var f3: CxF = CxF { re: 5.5 as f32, im: 6.6 as f32 };
var f4: CxF = CxF { re: 7.7 as f32, im: 8.8 as f32 };
var f5: CxF = CxF { re: 9.9 as f32, im: 10.1 as f32 };
var d1: CxD = CxD { re: 1.1, im: 2.2 };
var d2: CxD = CxD { re: 3.3, im: 4.4 };
var d3: CxD = CxD { re: 5.5, im: 6.6 };
var d4: CxD = CxD { re: 7.7, im: 8.8 };
var d5: CxD = CxD { re: 9.9, im: 10.1 };
var ld1: CxL = CxL { re: 1.1, im: 2.2 };
var ld2: CxL = CxL { re: 3.3, im: 4.4 };
var ld3: CxL = CxL { re: 5.5, im: 6.6 };
var ld4: CxL = CxL { re: 7.7, im: 8.8 };
var ld5: CxL = CxL { re: 9.9, im: 10.1 };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn check_float(a: i32, a1: CxF, a2: CxF, a3: CxF, a4: CxF, a5: CxF) -> void {
    unsafe {
        if (a1.re != f1.re || a1.im != f1.im || a2.re != f2.re || a2.im != f2.im || a3.re != f3.re || a3.im != f3.im || a4.re != f4.re || a4.im != f4.im || a5.re != f5.re || a5.im != f5.im) {
            abort();
        }
    }
}
fn check_double(a: i32, a1: CxD, a2: CxD, a3: CxD, a4: CxD, a5: CxD) -> void {
    unsafe {
        if (a1.re != d1.re || a1.im != d1.im || a2.re != d2.re || a2.im != d2.im || a3.re != d3.re || a3.im != d3.im || a4.re != d4.re || a4.im != d4.im || a5.re != d5.re || a5.im != d5.im) {
            abort();
        }
    }
}
fn check_long_double(a: i32, a1: CxL, a2: CxL, a3: CxL, a4: CxL, a5: CxL) -> void {
    unsafe {
        if (a1.re != ld1.re || a1.im != ld1.im || a2.re != ld2.re || a2.im != ld2.im || a3.re != ld3.re || a3.im != ld3.im || a4.re != ld4.re || a4.im != ld4.im || a5.re != ld5.re || a5.im != ld5.im) {
            abort();
        }
    }
}
fn main() -> i32 {
    var v1: CxF = CxF { re: 0.0 as f32, im: 0.0 as f32 };
    var v2: CxF = CxF { re: 0.0 as f32, im: 0.0 as f32 };
    var v3: CxF = CxF { re: 0.0 as f32, im: 0.0 as f32 };
    var v4: CxF = CxF { re: 0.0 as f32, im: 0.0 as f32 };
    var v5: CxF = CxF { re: 0.0 as f32, im: 0.0 as f32 };
    var w1: CxD = CxD { re: 0.0, im: 0.0 };
    var w2: CxD = CxD { re: 0.0, im: 0.0 };
    var w3: CxD = CxD { re: 0.0, im: 0.0 };
    var w4: CxD = CxD { re: 0.0, im: 0.0 };
    var w5: CxD = CxD { re: 0.0, im: 0.0 };
    var u1: CxL = CxL { re: 0.0, im: 0.0 };
    var u2: CxL = CxL { re: 0.0, im: 0.0 };
    var u3: CxL = CxL { re: 0.0, im: 0.0 };
    var u4: CxL = CxL { re: 0.0, im: 0.0 };
    var u5: CxL = CxL { re: 0.0, im: 0.0 };
    unsafe {
        v1 = f1;
        v2 = f2;
        v3 = f3;
        v4 = f4;
        v5 = f5;
        w1 = d1;
        w2 = d2;
        w3 = d3;
        w4 = d4;
        w5 = d5;
        u1 = ld1;
        u2 = ld2;
        u3 = ld3;
        u4 = ld4;
        u5 = ld5;
    }
    check_float(0, v1, v2, v3, v4, v5);
    check_double(0, w1, w2, w3, w4, w5);
    check_long_double(0, u1, u2, u3, u4, u5);
    exit(0);
    return 0;
}
