// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59643.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: N becomes a const-equivalent 32 spelled in the array
// c-note: sizes and loop bounds. The expected[] table becomes a
// c-note: file-scope var array (a float const aggregate would be
// c-note: E603) read in unsafe. The __DBL_MANT_DIG__ <= 35 early
// c-note: return is folded away (53 on this target). ptr
// c-note: parameters are read through local copies in unsafe
// c-note: with usize indices. __builtin_abort is abort.
extern "C" {
    fn abort() -> void;
}
var expected: [32]f64 = [0.0, 10.0, 44.0, 110.0, 232.0, 490.0, 1020.0, 2078.0, 4152.0, 8314.0, 16652.0, 33326.0, 66664.0, 133354.0, 266748.0, 533534.0, 1067064.0, 2134138.0, 4268300.0, 8536622.0, 17073256.0, 34146538.0, 68293116.0, 136586270.0, 273172536.0, 546345082.0, 1092690188.0, 2185380398.0, 4370760808.0, 8741521642.0, 17483043324.0, 6.0];
fn foo(a: ptr f64, b: ptr f64, c2: ptr f64, d: f64, e: f64, n: i32) -> void {
    unsafe {
        var ap: ptr f64 = a;
        var bp: ptr f64 = b;
        var cp: ptr f64 = c2;
        var ii: i32 = 1;
        while (ii < (n - 1)) {
            var iu: usize = ii as usize;
            ap[iu] = (d * (((bp[iu] + cp[iu]) + ap[(iu - (1 as usize))]) + ap[(iu + (1 as usize))])) + (e * ap[iu]);
            ii += 1;
        }
    }
}
fn main() -> i32 {
    var a: [32]f64 = [0.0, ..];
    var b: [32]f64 = [0.0, ..];
    var c2: [32]f64 = [0.0, ..];
    var ii: i32 = 0;
    while (ii < 32) {
        var iu: usize = ii as usize;
        a[iu] = (((ii & 3) as f64) * 2.0);
        b[iu] = (((ii & 7) as f64) - 4.0);
        c2[iu] = ((ii & 7) as f64);
        ii += 1;
    }
    foo((&a[0]) as ptr f64, (&b[0]) as ptr f64, (&c2[0]) as ptr f64, 2.0, 3.0, 32);
    ii = 0;
    while (ii < 32) {
        var iu: usize = ii as usize;
        var ev: f64 = 0.0;
        unsafe {
            ev = expected[iu];
        }
        if (a[iu] != ev) {
            abort();
        }
        ii += 1;
    }
    return 0;
}
