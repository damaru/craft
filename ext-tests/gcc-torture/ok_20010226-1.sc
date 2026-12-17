// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/20010226-1.c
// tags: portable c99 needs-libc needs-cpp
// c-note: #include <float.h> resolved by hand: LDBL_EPSILON is
// c-note: 2^-63 ~= 1.0842021724855044e-19 on the target. long double has
// c-note: no SafeC spelling and is represented as f64.
const LDBL_EPSILON: f64 = 1.0842021724855044e-19;
const EPS_LIMIT: f64 = 4.6566128730773926e-10;
const MASK32: c_ulong = ((0xffff as c_ulong) * (0x10000 as c_ulong)) + (0xffff as c_ulong);
const EXPECT: c_ulong = ((0x8ccc as c_ulong) << (16 as c_ulong)) | (0xcccc as c_ulong);
extern "C" {
    fn abort() -> void;
}
var dfrom: f64 = 1.1;
var m1: f64 = 0.0;
var m2: f64 = 0.0;
var mant_long: c_ulong = 0;

fn main() -> i32 {
    if LDBL_EPSILON > EPS_LIMIT {
        return 0;
    }
    unsafe {
        m1 = dfrom / 2.0;
        m2 = m1 * 4294967296.0;
        mant_long = (m2 as c_ulong) & MASK32;
    }
    unsafe {
        if mant_long == EXPECT {
            return 0;
        } else {
            abort();
        }
    }
    return 0;
}
