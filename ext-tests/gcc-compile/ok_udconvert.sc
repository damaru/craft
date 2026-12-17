// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/udconvert.c
// tags: portable c89
// c-note: K&R definitions normalized. 2147483648 is held in a typed
// c-note: c_ulonglong local and cast (a c_uint literal that large
// c-note: is E313); the ternary becomes if/return. u and d are
// c-note: var parameters because the bodies assign them.
fn unsigned_to_double1(u: c_uint) -> f64 {
    var d: f64 = (u as i32) as f64;
    var si: i32 = u as i32;
    if (si < 0) {
        return d + 4294967296.0;
    }
    return d;
}
fn unsigned_to_double2(var u: c_uint) -> f64 {
    var half: c_ulonglong = 2147483648;
    var d: f64 = 0.0;
    u = u - (half as c_uint);
    d = (u as i32) as f64;
    return d + 2147483648.0;
}
fn double_to_unsigned(var d: f64) -> c_uint {
    var half: c_ulonglong = 2147483648;
    var di: i32 = 0;
    d = d + 2147483648.0;
    di = d as i32;
    return (di as c_uint) - (half as c_uint);
}
