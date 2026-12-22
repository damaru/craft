// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr27341-1.c
// tags: portable c99 gcc-ext
// c-note: double _Complex becomes the cx_double (re, im) pair;
// c-note: *ccs == 0 compares both parts, and the __imag__ store
// c-note: sets the im part. R_NaReal is a defined var global
// c-note: (TI-43), read inside unsafe.
struct cx_double {
    re: f64,
    im: f64
}
var R_NaReal: f64 = 0.0;
fn z_atan2(r: ptr cx_double, ccs: ptr cx_double) -> void {
    unsafe {
        var iszero: bool = (((*ccs).re == 0.0) && ((*ccs).im == 0.0));
        if (iszero) {
            (*r).im = R_NaReal;
        }
    }
}
