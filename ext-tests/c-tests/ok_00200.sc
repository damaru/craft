// source: refs/c-testsuite/tests/single-exec/00200.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 0 test(s) failed
// c-note: the PTYPE/CHECK/TEST1..TEST4 macros are expanded by hand into
// 128 check calls (8 operand casts x 8 shift-count types, for the values
// 1 and -1); the cast operands are held in the v* variables because a
// bare literal on the left of << takes the shift count's type; SafeC has
// no integer promotions and sizeof takes a type, so each ptype_* helper
// spells the C promoted type of its operand (short and unsigned short
// promote to int, as in C); the shift result has the left operand's type
// in SafeC and the promoted left operand's type in C, which gives the
// same sizeof; -1 in an unsigned type is 0 - 1 as in C; argc drives
// debug as in C
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
var debug: i32 = 0;
var nfailed: i32 = 0;
fn check(s: str, arg1: i32, shift: i32) -> void { unsafe {
    var failed: i32 = (arg1 != shift) as i32;
    if (debug != 0 || failed != 0) {
        var r: c_int = printf("%s %d %d\n", s, arg1, shift);
    }
    nfailed += failed;
} }
fn ptype_short(m: c_short) -> i32 {
    var sign: i32 = if (m < 0 || -m < 0) { -1 } else { 1 };
    return sign * (sizeof(c_int) as i32);
}
fn ptype_ushort(m: c_ushort) -> i32 {
    var sign: i32 = if (m < 0 || -(m as c_int) < 0) { -1 } else { 1 };
    return sign * (sizeof(c_int) as i32);
}
fn ptype_int(m: c_int) -> i32 {
    var sign: i32 = if (m < 0 || -m < 0) { -1 } else { 1 };
    return sign * (sizeof(c_int) as i32);
}
fn ptype_uint(m: c_uint) -> i32 {
    var sign: i32 = if (m < 0 || (0 - m) < 0) { -1 } else { 1 };
    return sign * (sizeof(c_int) as i32);
}
fn ptype_long(m: c_long) -> i32 {
    var sign: i32 = if (m < 0 || -m < 0) { -1 } else { 1 };
    return sign * (sizeof(c_long) as i32);
}
fn ptype_ulong(m: c_ulong) -> i32 {
    var sign: i32 = if (m < 0 || (0 - m) < 0) { -1 } else { 1 };
    return sign * (sizeof(c_long) as i32);
}
fn ptype_longlong(m: c_longlong) -> i32 {
    var sign: i32 = if (m < 0 || -m < 0) { -1 } else { 1 };
    return sign * (sizeof(c_longlong) as i32);
}
fn ptype_ulonglong(m: c_ulonglong) -> i32 {
    var sign: i32 = if (m < 0 || (0 - m) < 0) { -1 } else { 1 };
    return sign * (sizeof(c_ulonglong) as i32);
}
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 { unsafe {
    debug = (argc > 1) as i32;
    var cs: c_short = 1;
    var cus: c_ushort = 1;
    var ci: c_int = 1;
    var cu: c_uint = 1;
    var cl: c_long = 1;
    var cul: c_ulong = 1;
    var cll: c_longlong = 1;
    var cull: c_ulonglong = 1;
    var v0: c_short = 1;
    var v1: c_ushort = 1;
    var v2: c_int = 1;
    var v3: c_uint = 1;
    var v4: c_long = 1;
    var v5: c_ulong = 1;
    var v6: c_longlong = 1;
    var v7: c_ulonglong = 1;
    var v8: c_short = -1;
    var v9: c_ushort = 0 - 1;
    var v10: c_int = -1;
    var v11: c_uint = 0 - 1;
    var v12: c_long = -1;
    var v13: c_ulong = 0 - 1;
    var v14: c_longlong = -1;
    var v15: c_ulonglong = 0 - 1;
    check("(short)(1)", ptype_short(v0), ptype_short(v0 << cs));
    check("(short)(1)", ptype_short(v0), ptype_short(v0 << cus));
    check("(short)(1)", ptype_short(v0), ptype_short(v0 << ci));
    check("(short)(1)", ptype_short(v0), ptype_short(v0 << cu));
    check("(short)(1)", ptype_short(v0), ptype_short(v0 << cl));
    check("(short)(1)", ptype_short(v0), ptype_short(v0 << cul));
    check("(short)(1)", ptype_short(v0), ptype_short(v0 << cll));
    check("(short)(1)", ptype_short(v0), ptype_short(v0 << cull));
    check("(short)(-1)", ptype_short(v8), ptype_short(v8 << cs));
    check("(short)(-1)", ptype_short(v8), ptype_short(v8 << cus));
    check("(short)(-1)", ptype_short(v8), ptype_short(v8 << ci));
    check("(short)(-1)", ptype_short(v8), ptype_short(v8 << cu));
    check("(short)(-1)", ptype_short(v8), ptype_short(v8 << cl));
    check("(short)(-1)", ptype_short(v8), ptype_short(v8 << cul));
    check("(short)(-1)", ptype_short(v8), ptype_short(v8 << cll));
    check("(short)(-1)", ptype_short(v8), ptype_short(v8 << cull));
    check("(unsigned short)(1)", ptype_ushort(v1), ptype_ushort(v1 << cs));
    check("(unsigned short)(1)", ptype_ushort(v1), ptype_ushort(v1 << cus));
    check("(unsigned short)(1)", ptype_ushort(v1), ptype_ushort(v1 << ci));
    check("(unsigned short)(1)", ptype_ushort(v1), ptype_ushort(v1 << cu));
    check("(unsigned short)(1)", ptype_ushort(v1), ptype_ushort(v1 << cl));
    check("(unsigned short)(1)", ptype_ushort(v1), ptype_ushort(v1 << cul));
    check("(unsigned short)(1)", ptype_ushort(v1), ptype_ushort(v1 << cll));
    check("(unsigned short)(1)", ptype_ushort(v1), ptype_ushort(v1 << cull));
    check("(unsigned short)(-1)", ptype_ushort(v9), ptype_ushort(v9 << cs));
    check("(unsigned short)(-1)", ptype_ushort(v9), ptype_ushort(v9 << cus));
    check("(unsigned short)(-1)", ptype_ushort(v9), ptype_ushort(v9 << ci));
    check("(unsigned short)(-1)", ptype_ushort(v9), ptype_ushort(v9 << cu));
    check("(unsigned short)(-1)", ptype_ushort(v9), ptype_ushort(v9 << cl));
    check("(unsigned short)(-1)", ptype_ushort(v9), ptype_ushort(v9 << cul));
    check("(unsigned short)(-1)", ptype_ushort(v9), ptype_ushort(v9 << cll));
    check("(unsigned short)(-1)", ptype_ushort(v9), ptype_ushort(v9 << cull));
    check("(int)(1)", ptype_int(v2), ptype_int(v2 << cs));
    check("(int)(1)", ptype_int(v2), ptype_int(v2 << cus));
    check("(int)(1)", ptype_int(v2), ptype_int(v2 << ci));
    check("(int)(1)", ptype_int(v2), ptype_int(v2 << cu));
    check("(int)(1)", ptype_int(v2), ptype_int(v2 << cl));
    check("(int)(1)", ptype_int(v2), ptype_int(v2 << cul));
    check("(int)(1)", ptype_int(v2), ptype_int(v2 << cll));
    check("(int)(1)", ptype_int(v2), ptype_int(v2 << cull));
    check("(int)(-1)", ptype_int(v10), ptype_int(v10 << cs));
    check("(int)(-1)", ptype_int(v10), ptype_int(v10 << cus));
    check("(int)(-1)", ptype_int(v10), ptype_int(v10 << ci));
    check("(int)(-1)", ptype_int(v10), ptype_int(v10 << cu));
    check("(int)(-1)", ptype_int(v10), ptype_int(v10 << cl));
    check("(int)(-1)", ptype_int(v10), ptype_int(v10 << cul));
    check("(int)(-1)", ptype_int(v10), ptype_int(v10 << cll));
    check("(int)(-1)", ptype_int(v10), ptype_int(v10 << cull));
    check("(unsigned)(1)", ptype_uint(v3), ptype_uint(v3 << cs));
    check("(unsigned)(1)", ptype_uint(v3), ptype_uint(v3 << cus));
    check("(unsigned)(1)", ptype_uint(v3), ptype_uint(v3 << ci));
    check("(unsigned)(1)", ptype_uint(v3), ptype_uint(v3 << cu));
    check("(unsigned)(1)", ptype_uint(v3), ptype_uint(v3 << cl));
    check("(unsigned)(1)", ptype_uint(v3), ptype_uint(v3 << cul));
    check("(unsigned)(1)", ptype_uint(v3), ptype_uint(v3 << cll));
    check("(unsigned)(1)", ptype_uint(v3), ptype_uint(v3 << cull));
    check("(unsigned)(-1)", ptype_uint(v11), ptype_uint(v11 << cs));
    check("(unsigned)(-1)", ptype_uint(v11), ptype_uint(v11 << cus));
    check("(unsigned)(-1)", ptype_uint(v11), ptype_uint(v11 << ci));
    check("(unsigned)(-1)", ptype_uint(v11), ptype_uint(v11 << cu));
    check("(unsigned)(-1)", ptype_uint(v11), ptype_uint(v11 << cl));
    check("(unsigned)(-1)", ptype_uint(v11), ptype_uint(v11 << cul));
    check("(unsigned)(-1)", ptype_uint(v11), ptype_uint(v11 << cll));
    check("(unsigned)(-1)", ptype_uint(v11), ptype_uint(v11 << cull));
    check("(long)(1)", ptype_long(v4), ptype_long(v4 << cs));
    check("(long)(1)", ptype_long(v4), ptype_long(v4 << cus));
    check("(long)(1)", ptype_long(v4), ptype_long(v4 << ci));
    check("(long)(1)", ptype_long(v4), ptype_long(v4 << cu));
    check("(long)(1)", ptype_long(v4), ptype_long(v4 << cl));
    check("(long)(1)", ptype_long(v4), ptype_long(v4 << cul));
    check("(long)(1)", ptype_long(v4), ptype_long(v4 << cll));
    check("(long)(1)", ptype_long(v4), ptype_long(v4 << cull));
    check("(long)(-1)", ptype_long(v12), ptype_long(v12 << cs));
    check("(long)(-1)", ptype_long(v12), ptype_long(v12 << cus));
    check("(long)(-1)", ptype_long(v12), ptype_long(v12 << ci));
    check("(long)(-1)", ptype_long(v12), ptype_long(v12 << cu));
    check("(long)(-1)", ptype_long(v12), ptype_long(v12 << cl));
    check("(long)(-1)", ptype_long(v12), ptype_long(v12 << cul));
    check("(long)(-1)", ptype_long(v12), ptype_long(v12 << cll));
    check("(long)(-1)", ptype_long(v12), ptype_long(v12 << cull));
    check("(unsigned long)(1)", ptype_ulong(v5), ptype_ulong(v5 << cs));
    check("(unsigned long)(1)", ptype_ulong(v5), ptype_ulong(v5 << cus));
    check("(unsigned long)(1)", ptype_ulong(v5), ptype_ulong(v5 << ci));
    check("(unsigned long)(1)", ptype_ulong(v5), ptype_ulong(v5 << cu));
    check("(unsigned long)(1)", ptype_ulong(v5), ptype_ulong(v5 << cl));
    check("(unsigned long)(1)", ptype_ulong(v5), ptype_ulong(v5 << cul));
    check("(unsigned long)(1)", ptype_ulong(v5), ptype_ulong(v5 << cll));
    check("(unsigned long)(1)", ptype_ulong(v5), ptype_ulong(v5 << cull));
    check("(unsigned long)(-1)", ptype_ulong(v13), ptype_ulong(v13 << cs));
    check("(unsigned long)(-1)", ptype_ulong(v13), ptype_ulong(v13 << cus));
    check("(unsigned long)(-1)", ptype_ulong(v13), ptype_ulong(v13 << ci));
    check("(unsigned long)(-1)", ptype_ulong(v13), ptype_ulong(v13 << cu));
    check("(unsigned long)(-1)", ptype_ulong(v13), ptype_ulong(v13 << cl));
    check("(unsigned long)(-1)", ptype_ulong(v13), ptype_ulong(v13 << cul));
    check("(unsigned long)(-1)", ptype_ulong(v13), ptype_ulong(v13 << cll));
    check("(unsigned long)(-1)", ptype_ulong(v13), ptype_ulong(v13 << cull));
    check("(long long)(1)", ptype_longlong(v6), ptype_longlong(v6 << cs));
    check("(long long)(1)", ptype_longlong(v6), ptype_longlong(v6 << cus));
    check("(long long)(1)", ptype_longlong(v6), ptype_longlong(v6 << ci));
    check("(long long)(1)", ptype_longlong(v6), ptype_longlong(v6 << cu));
    check("(long long)(1)", ptype_longlong(v6), ptype_longlong(v6 << cl));
    check("(long long)(1)", ptype_longlong(v6), ptype_longlong(v6 << cul));
    check("(long long)(1)", ptype_longlong(v6), ptype_longlong(v6 << cll));
    check("(long long)(1)", ptype_longlong(v6), ptype_longlong(v6 << cull));
    check("(long long)(-1)", ptype_longlong(v14), ptype_longlong(v14 << cs));
    check("(long long)(-1)", ptype_longlong(v14), ptype_longlong(v14 << cus));
    check("(long long)(-1)", ptype_longlong(v14), ptype_longlong(v14 << ci));
    check("(long long)(-1)", ptype_longlong(v14), ptype_longlong(v14 << cu));
    check("(long long)(-1)", ptype_longlong(v14), ptype_longlong(v14 << cl));
    check("(long long)(-1)", ptype_longlong(v14), ptype_longlong(v14 << cul));
    check("(long long)(-1)", ptype_longlong(v14), ptype_longlong(v14 << cll));
    check("(long long)(-1)", ptype_longlong(v14), ptype_longlong(v14 << cull));
    check("(unsigned long long)(1)", ptype_ulonglong(v7), ptype_ulonglong(v7 << cs));
    check("(unsigned long long)(1)", ptype_ulonglong(v7), ptype_ulonglong(v7 << cus));
    check("(unsigned long long)(1)", ptype_ulonglong(v7), ptype_ulonglong(v7 << ci));
    check("(unsigned long long)(1)", ptype_ulonglong(v7), ptype_ulonglong(v7 << cu));
    check("(unsigned long long)(1)", ptype_ulonglong(v7), ptype_ulonglong(v7 << cl));
    check("(unsigned long long)(1)", ptype_ulonglong(v7), ptype_ulonglong(v7 << cul));
    check("(unsigned long long)(1)", ptype_ulonglong(v7), ptype_ulonglong(v7 << cll));
    check("(unsigned long long)(1)", ptype_ulonglong(v7), ptype_ulonglong(v7 << cull));
    check("(unsigned long long)(-1)", ptype_ulonglong(v15), ptype_ulonglong(v15 << cs));
    check("(unsigned long long)(-1)", ptype_ulonglong(v15), ptype_ulonglong(v15 << cus));
    check("(unsigned long long)(-1)", ptype_ulonglong(v15), ptype_ulonglong(v15 << ci));
    check("(unsigned long long)(-1)", ptype_ulonglong(v15), ptype_ulonglong(v15 << cu));
    check("(unsigned long long)(-1)", ptype_ulonglong(v15), ptype_ulonglong(v15 << cl));
    check("(unsigned long long)(-1)", ptype_ulonglong(v15), ptype_ulonglong(v15 << cul));
    check("(unsigned long long)(-1)", ptype_ulonglong(v15), ptype_ulonglong(v15 << cll));
    check("(unsigned long long)(-1)", ptype_ulonglong(v15), ptype_ulonglong(v15 << cull));
    var r: c_int = printf("%d test(s) failed\n", nfailed);
    return (nfailed != 0) as i32;
} }
