// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/complex-3.c
// tags: portable c99 gcc-ext
// c-note: _Complex float becomes the cx_float struct pair. x +
// c-note: __imag__ y adds y.im to the real part only; i = 5 sets
// c-note: (5, 0); t * i is componentwise complex multiplication. The
// c-note: bodiless g prototype becomes an extern "C" declaration.
struct cx_float {
    re: f32,
    im: f32
}
extern "C" {
    fn g(x: cx_float) -> void;
}
fn f(data: i32, x: cx_float, y: cx_float) -> cx_float {
    var i: cx_float = cx_float { re: 0.0, im: 0.0 };
    var t: cx_float = cx_float { re: 0.0, im: 0.0 };
    if (data != 0) {
        i = cx_float { re: x.re + y.im, im: x.im };
        g(i);
    } else {
        i = cx_float { re: 5.0, im: 0.0 };
    }
    t = cx_float { re: x.re + y.im, im: x.im };
    g(t);
    return cx_float { re: (t.re * i.re) - (t.im * i.im), im: (t.re * i.im) + (t.im * i.re) };
}
