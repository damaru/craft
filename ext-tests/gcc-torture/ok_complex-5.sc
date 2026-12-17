// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/complex-5.c
// tags: portable c99 needs-libc gcc-ext
// c-note: float __complex__ becomes struct CxF (re, im) and 1.0fi fills im;
// c-note: addition and the complex division 1.0f / z are componentwise
// c-note: (q = conj(z) / |z|^2). The x/y/w/z globals are copied into locals
// c-note: inside unsafe (globals are named gx/gy/gw/gz).
struct CxF { re: f32, im: f32 }
var gx: CxF = CxF { re: 1.0 as f32, im: 14.0 as f32 };
var gy: CxF = CxF { re: 7.0 as f32, im: 5.0 as f32 };
var gw: CxF = CxF { re: 8.0 as f32, im: 19.0 as f32 };
var gz: CxF = CxF { re: 0.0 as f32, im: 0.0 as f32 };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn p(a: CxF, b: CxF) -> CxF {
    return CxF { re: a.re + b.re, im: a.im + b.im };
}
fn main() -> i32 {
    var x: CxF = CxF { re: 0.0 as f32, im: 0.0 as f32 };
    var y: CxF = CxF { re: 0.0 as f32, im: 0.0 as f32 };
    var w: CxF = CxF { re: 0.0 as f32, im: 0.0 as f32 };
    var z: CxF = CxF { re: 0.0 as f32, im: 0.0 as f32 };
    unsafe {
        x = gx;
        y = gy;
        w = gw;
        z = gz;
    }
    z = p(x, y);
    var den: f32 = z.re * z.re + z.im * z.im;
    var q: CxF = CxF { re: z.re / den, im: (0.0 as f32 - z.im) / den };
    y = p(x, q);
    if (z.re != w.re || z.im != w.im) {
        abort();
    }
    exit(0);
    return 0;
}
