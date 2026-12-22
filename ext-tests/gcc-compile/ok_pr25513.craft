// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr25513.c
// tags: portable c99
// c-note: _Complex double is represented as a struct of (re, im)
// c-note: f64 parts, written componentwise. The function-local static
// c-note: becomes a file-scope var global, written inside unsafe.
// c-note: return t converts the complex value to i32 (its real part).
struct complex_t {
    re: f64,
    im: f64
}
var ct: complex_t = complex_t { re: 0.0, im: 0.0 };
fn f() -> i32 {
    for (var i: i32 = 0; i < 2; i += 1) {
        for (var j: i32 = 0; j < 2; j += 1) {
            unsafe {
                ct.re = 0.5;
                ct.im = 0.0;
            }
        }
    }
    var r: i32 = 0;
    unsafe {
        r = ct.re as i32;
    }
    return r;
}
