// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/mzero4.c
// tags: portable c89 needs-libc
// c-note: sin/tan/atan and float forms are declared in an extern "C"
// c-note: block (the float forms are not in c99.sc; the double forms are
// c-note: declared the same way for one consistent spelling).
// c-note: sizeof(double)/sizeof(float) are the literals 8 and 4;
// c-note: -0.0 locals name the negative-zero arguments.
extern "C" {
    fn abort() -> void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
    fn sin(x: f64) -> f64;
    fn tan(x: f64) -> f64;
    fn atan(x: f64) -> f64;
    fn sinf(x: f32) -> f32;
    fn tanf(x: f32) -> f32;
    fn atanf(x: f32) -> f32;
}
fn expectd(value: f64, expected: f64) -> void {
    var r: c_int = 0 as c_int;
    unsafe {
        r = memcmp((&value) as ptr const void, (&expected) as ptr const void, 8 as usize);
    }
    if (value != expected || r != (0 as c_int)) {
        abort();
    }
}
fn expectf(value: f32, expected: f32) -> void {
    var r: c_int = 0 as c_int;
    unsafe {
        r = memcmp((&value) as ptr const void, (&expected) as ptr const void, 4 as usize);
    }
    if (value != expected || r != (0 as c_int)) {
        abort();
    }
}
fn main() -> i32 {
    var nzd: f64 = -0.0;
    var nzf: f32 = -0.0;
    var zd: f64 = 0.0;
    var zf: f32 = 0.0;
    expectd(sin(zd), zd);
    expectd(tan(zd), zd);
    expectd(atan(zd), zd);
    expectd(sin(nzd), nzd);
    expectd(tan(nzd), nzd);
    expectd(atan(nzd), nzd);
    expectf(sinf(zf), zf);
    expectf(tanf(zf), zf);
    expectf(atanf(zf), zf);
    expectf(sinf(nzf), nzf);
    expectf(tanf(nzf), nzf);
    expectf(atanf(nzf), nzf);
    return 0;
}
