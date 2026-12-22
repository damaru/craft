// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42196-1.c
// tags: portable c89 gcc-ext
// c-note: __complex__ int becomes a (re, im) struct pair ci; the GNU
// c-note: __real__/__imag__ assignments become re/im field stores in
// c-note: unsafe. bar is a declaration-only extern "C" fn returning
// c-note: the double member type of the union.
struct ci {
    re: i32,
    im: i32
}
union U {
    d: f64,
    c: ci
}
var gd: f64 = 0.0;
extern "C" {
    fn bar(u: U) -> f64;
}
fn foo(b: i32, d: f64, c1: i32, c2: i32) -> f64 {
    var u: U = U { c: ci { re: 0, im: 0 } };
    var r: f64 = 0.0;
    if (b != 0) {
        unsafe {
            u.d = d;
            r = u.d;
        }
    } else {
        unsafe {
            u.c = ci { re: c1, im: c2 };
        }
        r = bar(u);
    }
    return r;
}
