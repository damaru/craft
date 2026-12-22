// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991213-1.c
// tags: portable c99 gcc-ext
// c-note: _Complex double becomes a struct pair (re, im); only the
// c-note: imaginary part is used, matching the GNU statement
// c-note: expressions and __imag__ accesses. Reads are in unsafe.
struct double_complex { re: f64, im: f64 }
fn p(t: ptr const double_complex, n: i32) -> void {
    var s: f64 = 0.0;
    {
        var arg: double_complex = double_complex { re: 0.0, im: 0.0 };
        unsafe {
            arg = t[(n / 2) as usize];
        }
        s = arg.im;
    }
    for (var i: i32 = 1; i < (n / 2); i += 1) {
        var arg: double_complex = double_complex { re: 0.0, im: 0.0 };
        unsafe {
            arg = t[i as usize];
        }
        s += 2.0 * arg.im;
    }
}
