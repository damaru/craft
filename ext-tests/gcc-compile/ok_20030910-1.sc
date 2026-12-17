// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030910-1.c
// tags: portable c89 gcc-ext
// c-note: __complex double becomes a struct pair complex_d; the
// c-note: dc * dc product is expanded componentwise and
// c-note: __real__ is its re field; test is renamed test_fn
// c-note: (reserved word).
struct complex_d {
    re: f64,
    im: f64
}
fn test_fn() -> void {
    var dc: complex_d = complex_d { re: 0.0, im: 0.0 };
    var d: f64 = 0.0;
    d = dc.re * dc.re - dc.im * dc.im;
}
