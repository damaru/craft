// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr29695-1.c
// tags: portable c89 needs-libc
// c-note: constants above i32 max (0x80000000LL, 0x380000000LL,
// c-note: -2147483648LL) are composed from 16-bit chunks and small
// c-note: multiplications (literals above i32 max are E313 even with
// c-note: a wide cast suffix). (char)128 and (int)0x80000000 in the
// c-note: early-return test become wrapping casts through c_schar /
// c-note: c_uint to i32. The ternaries become early returns after
// c-note: a local mask value is computed.
extern "C" {
    fn abort() -> void;
}
fn f1() -> i32 {
    var a: i32 = 128;
    if ((a & 128) != 0) {
        return 128;
    }
    return 0;
}
fn f2() -> i32 {
    var a: c_uchar = (128 as i32) as c_uchar;
    if (((a as i32) & 128) != 0) {
        return 128;
    }
    return 0;
}
fn f3() -> i32 {
    var a: c_uchar = (128 as i32) as c_uchar;
    if (((a as i32) & 128) != 0) {
        return 896;
    }
    return 0;
}
fn f4() -> i32 {
    var a: c_uchar = (128 as i32) as c_uchar;
    if (((a as i32) & 128) != 0) {
        return -128;
    }
    return 0;
}
fn f5() -> c_longlong {
    var m: c_longlong = (32768 as c_longlong) * (65536 as c_longlong);
    var a: c_longlong = m;
    if ((a & m) != 0) {
        return m;
    }
    return 0;
}
fn f6() -> c_longlong {
    var m: c_longlong = (32768 as c_longlong) * (65536 as c_longlong);
    var a: c_uint = ((32768 as u32) * (65536 as u32)) as c_uint;
    if (((a as c_longlong) & m) != 0) {
        return m;
    }
    return 0;
}
fn f7() -> c_longlong {
    var m: c_longlong = ((((3 as c_longlong) * (65536 as c_longlong)) + (32768 as c_longlong)) * (65536 as c_longlong));
    var a: c_uint = (((32768 as u32) * (65536 as u32)) as c_uint);
    if (((a as c_longlong) & m) != 0) {
        return m;
    }
    return 0;
}
fn f8() -> c_longlong {
    var m: c_longlong = (32768 as c_longlong) * (65536 as c_longlong);
    var a: c_uint = ((32768 as u32) * (65536 as u32)) as c_uint;
    if (((a as c_longlong) & m) != 0) {
        return 0 as c_longlong - m;
    }
    return 0;
}
fn main() -> i32 {
    var p31: c_longlong = (32768 as c_longlong) * (65536 as c_longlong);
    var p38: c_longlong = ((((3 as c_longlong) * (65536 as c_longlong)) + (32768 as c_longlong)) * (65536 as c_longlong));
    var n31: c_longlong = 0 as c_longlong - p31;
    var ch: i32 = ((128 as i32) as c_schar) as i32;
    var iw: i32 = (((32768 as u32) * (65536 as u32)) as c_uint) as i32;
    if (ch != -128 || iw != (0 - 2147483647 - 1)) {
        return 0;
    }
    if (f1() != 128) { abort(); }
    if (f2() != 128) { abort(); }
    if (f3() != 896) { abort(); }
    if (f4() != -128) { abort(); }
    if (f5() != p31) { abort(); }
    if (f6() != p31) { abort(); }
    if (f7() != p38) { abort(); }
    if (f8() != n31) { abort(); }
    return 0;
}
