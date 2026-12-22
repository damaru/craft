// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35043.c
// tags: portable c89
// c-note: long double maps to f64 (no wider float type). The cast of
// c-note: data + 2*i*stride to the complex pointer is spelled as a usize
// c-note: computation (element offset times sizeof(f64)) cast back to the
// c-note: pointer inside unsafe. Field reads of v are sequenced through
// c-note: temps.
struct gsl_complex_long_double { dat: [2]f64 }
struct gsl_vector_complex_long_double { size: usize, stride: usize, data: ptr f64 }
fn gsl_vector_complex_long_double_set_zero(v: ptr gsl_vector_complex_long_double) -> void {
    var data: ptr f64 = null;
    var n: usize = 0;
    var stride: usize = 0;
    unsafe {
        data = (*v).data;
        n = (*v).size;
        stride = (*v).stride;
    }
    var zero: gsl_complex_long_double = gsl_complex_long_double { dat: [0.0, 0.0] };
    for (var i: usize = 0; i < n; i += 1) {
        unsafe {
            var off: usize = (2 * i * stride) * sizeof(f64);
            var target: ptr gsl_complex_long_double = ((data as usize) + off) as ptr gsl_complex_long_double;
            *target = zero;
        }
    }
}
