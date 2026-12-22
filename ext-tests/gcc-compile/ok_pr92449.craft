// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr92449.c
// tags: portable c99 gcc-ext
// c-note: the dg -ffast-math/-fno-cx-limited-range options are
// c-note: dropped. _Complex double becomes a struct pair; the
// c-note: imaginary literal 5.0fi denominator (4 - 5i) divides
// c-note: by multiplying with its conjugate over 41.
struct complex_d {
    re: f64,
    im: f64
}
fn do_div(a: ptr complex_d, b: ptr complex_d) -> void {
    unsafe {
        var bv: complex_d = *b;
        var rv: complex_d = complex_d { re: (((bv.re * 4.0) - (bv.im * 5.0)) / 41.0), im: (((bv.re * 5.0) + (bv.im * 4.0)) / 41.0) };
        *a = rv;
    }
}
