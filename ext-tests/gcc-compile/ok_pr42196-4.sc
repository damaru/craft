// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42196-4.c
// tags: portable c89 gcc-ext
// c-note: __complex__ int/float become (re, im) struct pairs; the GNU
// c-note: __real__/__imag__ reads become re/im field reads in unsafe
// c-note: (int parts cast with as f32). bar is a declaration-only
// c-note: extern "C" fn.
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
    fn bar(a: f32, b: f32) -> f32;
}
fn foo(b: i32, u: U) -> f32 {
    var f1: f32 = 0.0;
    var f2: f32 = 0.0;
    var r: f32 = 0.0;
    if (b != 0) {
        unsafe {
            f1 = u.cf.re;
            f2 = u.cf.im;
        }
    } else {
        unsafe {
            f1 = u.ci.re as f32;
            f2 = u.ci.im as f32;
        }
    }
    r = bar(f1, f2);
    return r;
}
