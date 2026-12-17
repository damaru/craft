// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr39228.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: __builtin_isinff/isinf/isinfl become extern libc
// c-note: isinff/isinf declarations; long double maps to f64 (testl
// c-note: is then the double test) and __LDBL_MAX__ to __DBL_MAX__.
// c-note: fn test is renamed test_d (test is a reserved name);
// c-note: __FLT_MAX__/__DBL_MAX__ are folded to float literals;
// c-note: __attribute__((always_inline)) is dropped.
extern "C" {
    fn abort() -> void;
    fn isinff(x: f32) -> c_int;
    fn isinf(x: f64) -> c_int;
}
fn testf(b: f32) -> i32 {
    var c: f32 = 1.01 * b;
    return isinff(c) as i32;
}
fn test_d(b: f64) -> i32 {
    var c: f64 = 1.01 * b;
    return isinf(c) as i32;
}
fn testl(b: f64) -> i32 {
    var c: f64 = 1.01 * b;
    return isinf(c) as i32;
}
fn main() -> i32 {
    if (testf(3.4028235e38) < 1) {
        abort();
    }
    if (test_d(1.7976931348623157e308) < 1) {
        abort();
    }
    if (testl(1.7976931348623157e308) < 1) {
        abort();
    }
    return 0;
}
