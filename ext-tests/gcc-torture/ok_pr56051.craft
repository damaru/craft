// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr56051.c
// tags: portable c99 needs-libc needs-cpp
// c-note: __CHAR_BIT__ is 8 and sizeof(int) * __CHAR_BIT__ is 32; the
// c-note: #if on long long size resolves to the taken branch. 2ULL << 32
// c-note: is composed as 2 * 65536 * 65536 in c_ulonglong. The wide
// c-note: shifts are done in c_ulonglong (the C int shift by 31 at the
// c-note: declared unsigned long long objects relies on the gcc result
// c-note: 1ULL << 31 rather than signed overflow).
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var x1: [1]c_uchar = [0 as c_uchar];
    var s1: c_uint = 8 as c_uint;
    var a1: i32 = if ((x1[0] as i32) < (((1 << (s1 as i32)) as c_uchar) as i32)) { 1 } else { 0 };
    var y1: c_uchar = (1 << (s1 as i32)) as c_uchar;
    var b1: i32 = if ((x1[0] as i32) < (y1 as i32)) { 1 } else { 0 };
    if (a1 != b1) {
        abort();
    }
    var p32: c_ulonglong = (65536 as c_ulonglong) * (65536 as c_ulonglong);
    var x2: [1]c_ulonglong = [(2 as c_ulonglong) * p32];
    var s2: c_uint = 31 as c_uint;
    var a2: i32 = if (x2[0] >= (((1 << (s2 as i32)) as c_uint) as c_ulonglong)) { 1 } else { 0 };
    var y2: c_ulonglong = (1 as c_ulonglong) << (s2 as c_ulonglong);
    var b2: i32 = if (x2[0] >= y2) { 1 } else { 0 };
    if (a2 != b2) {
        abort();
    }
    var x3: [1]c_ulonglong = [(2 as c_ulonglong) * p32];
    var s3: c_uint = 31 as c_uint;
    var a3: i32 = if (x3[0] >= (((1 as c_uint) << s3) as c_ulonglong)) { 1 } else { 0 };
    var y3: c_ulonglong = (1 as c_ulonglong) << (s3 as c_ulonglong);
    var b3: i32 = if (x3[0] >= y3) { 1 } else { 0 };
    if (a3 != b3) {
        abort();
    }
    return 0;
}
