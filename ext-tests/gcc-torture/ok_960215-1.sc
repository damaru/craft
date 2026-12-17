// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960215-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: long double has no SafeC spelling and maps to f64. All
// c-note: accesses to the var globals are inside unsafe in main.
var C: f64 = 2.0;
var U: f64 = 1.0;
var Y2: f64 = 3.0;
var Y1: f64 = 1.0;
var X: f64 = 0.0;
var Y: f64 = 0.0;
var Z: f64 = 0.0;
var T: f64 = 0.0;
var R: f64 = 0.0;
var S: f64 = 0.0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    unsafe {
        X = (C + U) * Y2;
        Y = C - U - U;
        Z = C + U + U;
        T = (C - U) * Y1;
        X = X - (Z + U);
        R = Y * Y1;
        S = Z * Y2;
        T = T - Y;
        Y = (U - Y) + R;
        Z = S - (Z + U + U);
        R = (Y2 + U) * Y1;
        Y1 = Y2 * Y1;
        R = R - Y2;
        Y1 = Y1 - 0.5;
        if (Z != 6.0) {
            abort();
        }
        exit(0);
    }
    return 0;
}
