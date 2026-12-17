// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr54559.c
// tags: portable c99 gcc-ext
// c-note: _Complex double becomes the cx struct pair (re, im);
// c-note: __extension__ 1.0iF is the imaginary unit (0, 1), so
// c-note: y * (0, 1) is (0, y) and x + that is (x, y).
struct cx {
    re: f64,
    im: f64
}
fn foo(x: f64, y: f64) -> cx {
    var iu: cx = cx { re: 0.0, im: 1.0 };
    var p: cx = cx { re: (y * iu.re) - (y * iu.im) * 0.0, im: y };
    return cx { re: x + p.re, im: p.im };
}
