// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr79121.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: __attribute__ dropped; the __SIZEOF_INT__ typedef branch is
// c-note: resolved by hand to int32_t = i32, uint32_t = c_uint (aliases
// c-note: to prelude names are avoided); constants above i32 max are
// c-note: composed from 16-bit chunks (E313) and 0xf0000000 is built in
// c-note: u32 then cast to i32.
extern "C" {
    fn abort() -> void;
}
fn f1(x: i32) -> c_ulonglong {
    return (x as c_ulonglong) << 4;
}
fn f2(x: c_uint) -> c_longlong {
    return (x as c_longlong) << 4;
}
fn f3(x: c_uint) -> c_ulonglong {
    return (x as c_ulonglong) << 4;
}
fn f4(x: i32) -> c_longlong {
    return (x as c_longlong) << 4;
}
fn main() -> i32 {
    var xu: u32 = ((61440 as u32) * (65536 as u32) + (0 as u32));
    var xi: i32 = xu as i32;
    var exp1: c_ulonglong = ((((65535 as c_ulonglong) * (65536 as c_ulonglong) + (65535 as c_ulonglong)) * (65536 as c_ulonglong) + (0 as c_ulonglong)) * (65536 as c_ulonglong) + (0 as c_ulonglong));
    var exp2: c_ulonglong = ((((0 as c_ulonglong) * (65536 as c_ulonglong) + (15 as c_ulonglong)) * (65536 as c_ulonglong) + (0 as c_ulonglong)) * (65536 as c_ulonglong) + (0 as c_ulonglong));
    if (f1(xi) != exp1) {
        abort();
    }
    if (f2(xu as c_uint) != (exp2 as c_longlong)) {
        abort();
    }
    if (f3(xu as c_uint) != exp2) {
        abort();
    }
    if (f4(xi) != (exp1 as c_longlong)) {
        abort();
    }
    return 0;
}
