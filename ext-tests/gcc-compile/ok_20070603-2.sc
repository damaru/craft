// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070603-2.c
// tags: portable c99 gcc-ext
// c-note: _Complex double is represented as a struct pair (re, im) of
// c-note: f64. __real__ x is x.re. The typedef _Complex double ar[] and
// c-note: ar* parameter are spelled ptr ptr complex_d (a pointer to an
// c-note: array of complex), so (*a)[i] indexes as in C. Assigning a
// c-note: double to a complex zeroes the imaginary part; the sum is
// c-note: sequenced through a temporary before the stores.
struct complex_d {
    re: f64,
    im: f64
}
fn f(a: ptr ptr complex_d, n: c_uint) -> void {
    for (var i: c_uint = 0; i < n; i += 1) {
        var t: f64 = 0.0;
        unsafe {
            t = (*a)[((i + 1) * 4) as usize].re + (*a)[(i * 4) as usize].re;
            (*a)[(i * 4) as usize].re = t;
            (*a)[(i * 4) as usize].im = 0.0;
        }
    }
}
