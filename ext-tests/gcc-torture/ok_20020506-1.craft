// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020506-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the limits.h bounds are expanded; the three constant masks
// c-note: (2^7, 2^15, 2^31, 2^63) are built with shifts; each test is
// c-note: generated with explicit casts for the C usual conversions.
use libc = cinclude("stdlib.h");
fn test1(v: c_schar, set: i32) -> void {
    var m: i32 = 0;
    if (((v as i32) & 128) == 0) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
    if (((v as i32) & 128) != 0) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v as i32) & 128) == 128) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v as i32) & 128) != 128) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
}
fn test2(v: c_uchar, set: i32) -> void {
    var m: i32 = 0;
    if (((v as i32) & 128) == 0) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
    if (((v as i32) & 128) != 0) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v as i32) & 128) == 128) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v as i32) & 128) != 128) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
}
fn test3(v: c_short, set: i32) -> void {
    var m: i32 = 0;
    if (((v as i32) & 32768) == 0) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
    if (((v as i32) & 32768) != 0) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v as i32) & 32768) == 32768) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v as i32) & 32768) != 32768) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
}
fn test4(v: c_ushort, set: i32) -> void {
    var m: i32 = 0;
    if (((v as i32) & 32768) == 0) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
    if (((v as i32) & 32768) != 0) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v as i32) & 32768) == 32768) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v as i32) & 32768) != 32768) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
}
fn test5(i: i32, set: i32) -> void {
    var m: c_uint = ((1 as c_uint) << 31);
    if (((i as c_uint) & m) == 0 as c_uint) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
    if (((i as c_uint) & m) != 0 as c_uint) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((i as c_uint) & m) == m) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((i as c_uint) & m) != m) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
}
fn test6(v: c_uint, set: i32) -> void {
    var m: c_uint = ((1 as c_uint) << 31);
    if (((v) & m) == 0 as c_uint) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
    if (((v) & m) != 0 as c_uint) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v) & m) == m) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v) & m) != m) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
}
fn test7(v: c_longlong, set: i32) -> void {
    var m: c_ulonglong = ((1 as c_ulonglong) << 63);
    if (((v as c_ulonglong) & m) == 0 as c_ulonglong) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
    if (((v as c_ulonglong) & m) != 0 as c_ulonglong) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v as c_ulonglong) & m) == m) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v as c_ulonglong) & m) != m) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
}
fn test8(v: c_ulonglong, set: i32) -> void {
    var m: c_ulonglong = ((1 as c_ulonglong) << 63);
    if (((v) & m) == 0 as c_ulonglong) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
    if (((v) & m) != 0 as c_ulonglong) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v) & m) == m) {
        if (set == 0) { libc.abort(); }
    } else {
        if (set != 0) { libc.abort(); }
    }
    if (((v) & m) != m) {
        if (set != 0) { libc.abort(); }
    } else {
        if (set == 0) { libc.abort(); }
    }
}
fn main() -> i32 {
    test1(0 as c_schar, 0);
    test1(127 as c_schar, 0);
    test1((0 - 128) as c_schar, 1);
    test1(255 as c_schar, 1);
    test2(0 as c_uchar, 0);
    test2(127 as c_uchar, 0);
    test2((0 - 128) as c_uchar, 1);
    test2(255 as c_uchar, 1);
    test3(0 as c_short, 0);
    test3(32767 as c_short, 0);
    test3((0 - 32768) as c_short, 1);
    test3(65535 as c_short, 1);
    test4(0 as c_ushort, 0);
    test4(32767 as c_ushort, 0);
    test4((0 - 32768) as c_ushort, 1);
    test4(65535 as c_ushort, 1);
    test5(0, 0);
    test5(2147483647, 0);
    test5((0 - 2147483647 - 1), 1);
    test5((0 - 1), 1);
    test6(0 as c_uint, 0);
    test6(2147483647 as c_uint, 0);
    test6((0 - 2147483647 - 1) as c_uint, 1);
    test6((0 - 1) as c_uint, 1);
    test7(0 as c_longlong, 0);
    test7(((((0 - 1) as u64) >> 1) as c_longlong), 0);
    test7((((1 as u64) << 63) as c_longlong), 1);
    test7((((0 - 1) as u64) as c_longlong), 1);
    test8(0 as c_ulonglong, 0);
    test8((((((0 - 1) as u64) >> 1)) as c_ulonglong), 0);
    test8((((1 as c_ulonglong) << 63)), 1);
    test8(((((0 - 1) as u64)) as c_ulonglong), 1);
    return 0;
}
