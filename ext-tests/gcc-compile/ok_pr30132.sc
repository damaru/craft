// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr30132.c
// tags: portable c99 gcc-ext
// c-note: double _Complex becomes the cx_double (re, im) pair;
// c-note: *t == 0.0 compares both parts and -*t negates both.
struct cx_double {
    re: f64,
    im: f64
}
fn testit(t: ptr cx_double) -> cx_double {
    unsafe {
        var v: cx_double = *t;
        if ((v.re == 0.0) && (v.im == 0.0)) {
            return cx_double { re: 0.0, im: 0.0 };
        }
        return cx_double { re: 0.0 - v.re, im: 0.0 - v.im };
    }
}
