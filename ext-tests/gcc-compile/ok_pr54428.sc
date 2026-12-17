// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr54428.c
// tags: portable c99 gcc-ext needs-libc
// c-note: _Complex double becomes the cx struct pair (re, im);
// c-note: __builtin_cpow(x, 75) is rewritten as an extern "C" cpow
// c-note: declaration (incidental builtin); the complex arithmetic
// c-note: is componentwise. The dg-skip-if line is dropped.
struct cx {
    re: f64,
    im: f64
}
extern "C" {
    fn cpow(x: cx, y: cx) -> cx;
}
fn foo(x: cx, y: cx, z: f64, w: cx) -> cx {
    var pw: cx = cpow(x, cx { re: 75.0, im: 0.0 });
    var t: cx = cx { re: z * pw.re, im: z * pw.im };
    var u: cx = cx { re: (t.re * w.re) - (t.im * w.im), im: (t.re * w.im) + (t.im * w.re) };
    return cx { re: y.re - u.re, im: y.im - u.im };
}
