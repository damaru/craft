// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991202-1.c
// tags: portable c89
// c-note: extern float arrays become defined zero arrays read through
// c-note: pointers taken inside unsafe; the unused extern MAXNUMF is
// c-note: dropped. Library functions are extern "C" declarations and
// c-note: all conversions are explicit casts.
var A: [1]f32 = [0.0];
var B: [1]f32 = [0.0];
extern "C" {
    fn chbevlf(x: f32, tbl: ptr f32, n: i32) -> f32;
    fn expf(x: f32) -> f32;
    fn i1f(x: f32) -> f32;
    fn logf(x: f32) -> f32;
    fn sqrtf(x: f32) -> f32;
}
fn k1f(xx: f32) -> f32 {
    var x: f32 = xx;
    var ap: ptr f32 = null;
    var bp: ptr f32 = null;
    unsafe {
        ap = (&A[0]) as ptr f32;
        bp = (&B[0]) as ptr f32;
    }
    if (x <= 2.0) {
        var y: f32 = (x * x) - 2.0;
        y = (logf((0.5 as f32) * x) * i1f(x)) + (chbevlf(y, ap, 7) / x);
        return y;
    }
    return (expf(0.0 - x) * chbevlf(((8.0 as f32) / x) - 2.0, bp, 10)) / sqrtf(x);
}
