// source: refs/tinycc/tests/tests2/142_int_conversion.c
// tags: portable c99 needs-libc
// run: uc=80 sc=ffffffffffffff80 us=8000 ss=ffffffffffff8000
// run: PASS
// run: c=79 uc=79 s=5679 us=5679
// run: PASS
// run: y=ffffffff80000000
// run: y=40000000
// run: uy=ffffffff80000000
// run: PASS
// c-note: volatile on the function-pointer globals is dropped.
// c-note: 64-bit sign-extension expectations (0xffffffff...80) are
// c-note: composed as negative values; 0x80000000 is composed in
// c-note: c_uint from 2147483647 + 1 (E313 literal caps, TI-06).
use io = cinclude("stdio.h");
fn get_uc() -> c_uchar { return 128 as c_uchar; }
fn get_sc() -> c_schar { return (0 - 128) as c_schar; }
fn get_us() -> c_ushort { return 32768 as c_ushort; }
fn get_ss() -> c_short { return (0 - 32768) as c_short; }
var fp_uc: () -> c_uchar = get_uc;
var fp_sc: () -> c_schar = get_sc;
var fp_us: () -> c_ushort = get_us;
var fp_ss: () -> c_short = get_ss;
fn promote_main() -> i32 {
    var ok: i32 = 1;
    var uc: c_ulonglong = 0;
    var sc: c_longlong = 0;
    var us: c_ulonglong = 0;
    var ss: c_longlong = 0;
    unsafe {
        uc = fp_uc() as c_ulonglong;
        sc = fp_sc() as c_longlong;
        us = fp_us() as c_ulonglong;
        ss = fp_ss() as c_longlong;
    }
    io.printf("uc=%llx sc=%llx us=%llx ss=%llx\n", uc, sc as c_ulonglong, us, ss as c_ulonglong);
    var esc: c_longlong = 0 - 128;
    var ess: c_longlong = 0 - 32768;
    if (uc != (128 as c_ulonglong)) {
        io.printf("FAIL: uc not zero-extended\n");
        ok = 0;
    }
    if (sc != esc) {
        io.printf("FAIL: sc not sign-extended\n");
        ok = 0;
    }
    if (us != (32768 as c_ulonglong)) {
        io.printf("FAIL: us not zero-extended\n");
        ok = 0;
    }
    if (ss != ess) {
        io.printf("FAIL: ss not sign-extended\n");
        ok = 0;
    }
    if (ok != 0) {
        io.printf("PASS\n");
        return 0;
    }
    io.printf("FAIL\n");
    return 1;
}
fn cast_main() -> i32 {
    var ok: i32 = 1;
    var x: i32 = 305419896;
    var c: c_char = (((x as c_char) as i32) + 1) as c_char;
    var uc: c_uchar = (((x as c_uchar) as i32) + 1) as c_uchar;
    var s: c_short = (((x as c_short) as i32) + 1) as c_short;
    var us: c_ushort = (((x as c_ushort) as i32) + 1) as c_ushort;
    io.printf("c=%x uc=%x s=%x us=%x\n", (c as c_uchar) as c_uint, uc as c_uint, (s as c_ushort) as c_uint, us as c_uint);
    if (c != (((120 as c_char) as i32) + 1) as c_char) {
        io.printf("FAIL: char conversion\n");
        ok = 0;
    }
    if (uc != (((120 as c_uchar) as i32) + 1) as c_uchar) {
        io.printf("FAIL: unsigned char conversion\n");
        ok = 0;
    }
    if (s != (((22136 as c_short) as i32) + 1) as c_short) {
        io.printf("FAIL: short conversion\n");
        ok = 0;
    }
    if (us != (((22136 as c_ushort) as i32) + 1) as c_ushort) {
        io.printf("FAIL: unsigned short conversion\n");
        ok = 0;
    }
    if (ok != 0) {
        io.printf("PASS\n");
        return 0;
    }
    io.printf("FAIL\n");
    return 1;
}
fn sign_main() -> i32 {
    var ok: i32 = 1;
    var x: i32 = 0 - 2147483647 - 1;
    var y: c_longlong = x as c_longlong;
    io.printf("y=%llx\n", y as c_ulonglong);
    var ey: c_longlong = 0 - 2147483647 - 1;
    if (y != ey) {
        io.printf("FAIL: int-to-long long sign-extension\n");
        ok = 0;
    }
    x = 1073741824;
    y = x as c_longlong;
    io.printf("y=%llx\n", y as c_ulonglong);
    if (y != (1073741824 as c_longlong)) {
        io.printf("FAIL: int-to-long long positive value\n");
        ok = 0;
    }
    var ux: c_uint = (2147483647 as c_uint) + (1 as c_uint);
    var uy: c_longlong = (ux as i32) as c_longlong;
    io.printf("uy=%llx\n", uy as c_ulonglong);
    if (uy != ey) {
        io.printf("FAIL: unsigned-to-int-to-long long sign-extension\n");
        ok = 0;
    }
    if (ok != 0) {
        io.printf("PASS\n");
        return 0;
    }
    io.printf("FAIL\n");
    return 1;
}
fn main() -> i32 {
    return promote_main() | cast_main() | sign_main();
}
