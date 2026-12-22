// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/m2.c
// tags: portable c89
// c-note: K&R definitions normalised: short/signed short/unsigned short map
// c-note: to c_short/c_short/c_ushort, char/signed char/unsigned char to
// c-note: c_char/c_schar/c_uchar. Widening reads are explicit casts.
fn store16(p: ptr c_short, a: c_short) -> void {
    unsafe {
        *p = a;
    }
}
fn sign_extend16(p: ptr c_short) -> i32 {
    var r: i32 = 0;
    unsafe {
        r = (*p) as i32;
    }
    return r;
}
fn zero_extend16(p: ptr c_ushort) -> c_uint {
    var r: c_uint = 0;
    unsafe {
        r = (*p) as c_uint;
    }
    return r;
}
fn store8(p: ptr c_char, a: c_char) -> void {
    unsafe {
        *p = a;
    }
}
fn sign_extend8(p: ptr c_schar) -> i32 {
    var r: i32 = 0;
    unsafe {
        r = (*p) as i32;
    }
    return r;
}
fn zero_extend8(p: ptr c_uchar) -> c_uint {
    var r: c_uint = 0;
    unsafe {
        r = (*p) as c_uint;
    }
    return r;
}
