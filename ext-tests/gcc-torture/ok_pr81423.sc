// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr81423.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) dropped; the sizeof guard in main is
// c-note: resolved by hand (false here); constants above i32 max are
// c-note: composed from 16-bit chunks (E313); ll + -2129105131 is
// c-note: computed modulo 2^64 as ll - 2129105131 in c_ulonglong, which
// c-note: gives the same bits for the following xor; the local ull3 in C
// c-note: shadows the global and is renamed ull3loc; globals in unsafe.
var ll: c_longlong = 0 as c_longlong;
const ull1: c_ulonglong = 1 as c_ulonglong;
var ull2: c_ulonglong = ((((42661 as c_ulonglong) * (65536 as c_ulonglong) + (65230 as c_ulonglong)) * (65536 as c_ulonglong) + (40341 as c_ulonglong)) * (65536 as c_ulonglong) + (4874 as c_ulonglong));
var ull3: c_ulonglong = 0 as c_ulonglong;
extern "C" {
    fn abort() -> void;
}
fn foo() -> c_ulonglong {
    unsafe {
        ll = (0 as c_longlong) - ((((19888 as c_ulonglong) * (65536 as c_ulonglong) + (5626 as c_ulonglong)) * (65536 as c_ulonglong) + (16295 as c_ulonglong)) * (65536 as c_ulonglong) + (51046 as c_ulonglong)) as c_longlong;
        var temp: c_longlong = ((((20170 as c_ulonglong) * (65536 as c_ulonglong) + (3555 as c_ulonglong)) * (65536 as c_ulonglong) + (23314 as c_ulonglong)) * (65536 as c_ulonglong) + (49845 as c_ulonglong)) as c_longlong - ll;
        ll = ((temp as c_uint) as c_longlong) - (((ull1 > 0 as c_ulonglong) as i32) as c_longlong);
        var t1: c_ulonglong = (ll as c_ulonglong) - (2129105131 as c_ulonglong);
        var t2: c_ulonglong = t1 ^ ((((36524 as c_ulonglong) * (65536 as c_ulonglong) + (36809 as c_ulonglong)) * (65536 as c_ulonglong) + (24146 as c_ulonglong)) * (65536 as c_ulonglong) + (37772 as c_ulonglong));
        var amt: c_ulonglong = t2 - ((((36524 as c_ulonglong) * (65536 as c_ulonglong) + (36809 as c_ulonglong)) * (65536 as c_ulonglong) + (17792 as c_ulonglong)) * (65536 as c_ulonglong) + (27289 as c_ulonglong));
        var shifted: c_longlong = (2067854353 as c_longlong) << (amt as i32);
        var uintv: c_uint = shifted as c_uint;
        var amt2: c_ulonglong = (((((10208 as c_ulonglong) * (65536 as c_ulonglong) + (34076 as c_ulonglong)) * (65536 as c_ulonglong) + (65403 as c_ulonglong)) * (65536 as c_ulonglong) + (65279 as c_ulonglong)) | ull2) - ((((42981 as c_ulonglong) * (65536 as c_ulonglong) + (65502 as c_ulonglong)) * (65536 as c_ulonglong) + (65535 as c_ulonglong)) * (65536 as c_ulonglong) + (65531 as c_ulonglong));
        var ull3loc: c_ulonglong = (uintv as c_ulonglong) >> (amt2 as i32);
        return ull3loc;
    }
}
fn main() -> i32 {
    unsafe {
        ull3 = foo();
        if (ull3 != 3998784 as c_ulonglong) {
            abort();
        }
    }
    return 0;
}
