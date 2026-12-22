// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110266.c
// tags: portable c99 needs-libc gcc-ext
// c-note: _Complex double is represented by its real/imaginary
// c-note: parts computed directly: __builtin_cexpi(n) is cos(n) +
// c-note: i*sin(n) and __real/__imag__ pick the parts, so the
// c-note: return is cos(n) * sin(n). cos/sin are extern "C"
// c-note: declarations (cinclude math.h exposes only sqrt, fabs,
// c-note: floor, ceil, pow, fmod).
extern "C" {
    fn cos(x: f64) -> f64;
    fn sin(x: f64) -> f64;
}
struct cx_double {
    re: f64,
    im: f64
}
fn PsyBufferUpdate(n: i32) -> f64 {
    if (n == 4) {
        var t: cx_double = cx_double { re: 0.0, im: 0.0 };
        t.re = cos(n as f64);
        t.im = sin(n as f64);
        return t.re * t.im;
    }
    return 0.0;
}
