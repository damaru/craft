// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070603-1.c
// tags: portable c99 gcc-ext
// c-note: _Complex double is represented as a struct pair (re, im) of
// c-note: f64. __real__ x is x.re. Assigning a double to a complex sets
// c-note: the real part and zeroes the imaginary part; the sum is
// c-note: sequenced through a temporary before the stores.
struct complex_d {
    re: f64,
    im: f64
}
fn f(a: ptr complex_d, n: c_uint) -> void {
    for (var i: c_uint = 0; i < n; i += 1) {
        var t: f64 = 0.0;
        unsafe {
            t = a[(i as usize) + 1].re + a[i as usize].re;
            a[i as usize].re = t;
            a[i as usize].im = 0.0;
        }
    }
}
