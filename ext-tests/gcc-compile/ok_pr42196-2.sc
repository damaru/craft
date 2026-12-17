// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42196-2.c
// tags: portable c89 gcc-ext
// c-note: __complex__ int/float become (re, im) struct pairs; the GNU
// c-note: __real__/__imag__ assignments to the float pair cast the
// c-note: double arguments with as f32, sequenced in unsafe. bar is a
// c-note: declaration-only extern "C" fn returning float.
struct ci {
    re: i32,
    im: i32
}
struct cf {
    re: f32,
    im: f32
}
union U {
    ci: ci,
    cf: cf
}
var gd: f32 = 0.0;
extern "C" {
    fn bar(u: U) -> f32;
}
fn foo(b: i32, f1: f64, f2: f64, c1: i32, c2: i32) -> f64 {
    var u: U = U { ci: ci { re: 0, im: 0 } };
    var r: f64 = 0.0;
    if (b != 0) {
        unsafe {
            u.cf = cf { re: f1 as f32, im: f2 as f32 };
        }
    } else {
        unsafe {
            u.ci = ci { re: c1, im: c2 };
        }
    }
    r = bar(u) as f64;
    return r;
}
