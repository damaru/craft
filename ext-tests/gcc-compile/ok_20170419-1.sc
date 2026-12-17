// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20170419-1.c
// tags: portable c89 gcc-ext
// c-note: __fpclassifyd is an extern "C" declaration. The
// c-note: __builtin_huge_val() result (HUGE_VAL, an infinity) is
// c-note: written as a large finite value times 10. The ternary at
// c-note: the end is sequenced through a local.
extern "C" {
    fn __fpclassifyd(x: f64) -> i32;
}
fn fdim(x: f64, y: f64) -> f64 {
    var c: i32 = __fpclassifyd(x);
    if (c == 0) {
        return x;
    }
    var cy: i32 = __fpclassifyd(y);
    if (cy == 0) {
        return y;
    }
    if (c == 1) {
        var hv: f64 = 1e308;
        hv = hv * 10.0;
        return hv;
    }
    var r: f64 = if (x > y) { x - y } else { 0.0 };
    return r;
}
