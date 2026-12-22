// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr99787-1.c
// tags: portable c99 gcc-ext
// c-note: _Complex float is spelled as a (re, im) f32 pair struct
// c-note: with componentwise add/multiply; the unused VLA f[foo_l]
// c-note: declaration is dropped and uninitialised n9 starts at 0.
struct complex_f { re: f32, im: f32 }
var foo_x_0: complex_f = complex_f { re: 0.0, im: 0.0 };
var foo_n11: i32 = 0;
var foo_i: i32 = 0;
var foo_l: i32 = 0;
var foo_s: complex_f = complex_f { re: 0.0, im: 0.0 };
var foo_f_0_0_0: ptr complex_f = null;
fn foo() -> void {
    unsafe {
        while (foo_i != 0) {
            var n9: i32 = 0;
            while (n9 < foo_l) {
                while (foo_n11 != 0) {
                    var tp_re: f32 = foo_f_0_0_0[n9 as usize].re * 0.0;
                    var tp_im: f32 = foo_f_0_0_0[n9 as usize].im * 0.0;
                    var pr: f32 = tp_re * foo_f_0_0_0[foo_n11 as usize].re - tp_im * foo_f_0_0_0[foo_n11 as usize].im;
                    var pi: f32 = tp_re * foo_f_0_0_0[foo_n11 as usize].im + tp_im * foo_f_0_0_0[foo_n11 as usize].re;
                    foo_s.re += pr;
                    foo_s.im += pi;
                    foo_n11 += 1;
                }
                n9 += 1;
            }
            foo_x_0.re += foo_s.re;
            foo_x_0.im += foo_s.im;
            foo_i += 1;
        }
    }
}
