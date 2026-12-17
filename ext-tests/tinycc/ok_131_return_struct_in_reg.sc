// source: refs/tinycc/tests/tests2/131_return_struct_in_reg.c
// tags: portable c89 needs-libc needs-cpp
// run: 05 0a
// run: 12 34
// run: 1245 5678
// run: 12345678 9abcdef0
// run: 123456789abcdef0 fedcba9876543210
// run: 1.0 2.0 3.0 4.0
// run:
// run: 05 0a
// run: 12 34
// run: 1245 5678
// run: 12345678 9abcdef0
// run: 123456789abcdef0 fedcba9876543210
// run: 1.0 2.0 3.0 4.0
// run:
// run: 05 0a
// run: 12 34
// run: 1245 5678
// run: 12345678 9abcdef0
// run: 123456789abcdef0 fedcba9876543210
// run: 1.0 2.0 3.0 4.0
// c-note: The def/chk macros are expanded by hand. s1's a:4/b:4
// c-note: bit-fields become plain c_uchar fields (the values fit
// c-note: in 4 bits and only field values are observed). Large hex
// c-note: constants are built in typed c_ulonglong locals and the
// c-note: zero-initialized globals are set from them in main.
// c-note: Fn f16 is renamed f_16 (f16 is reserved).
use io = cinclude("stdio.h");
struct s1 { a: c_uchar, b: c_uchar }
struct s2 { a: c_uchar, b: c_uchar }
struct s4 { a: c_ushort, b: c_ushort }
struct s8 { a: c_uint, b: c_uint }
struct s16 { a: c_ulonglong, b: c_ulonglong }
struct s_f4 { a: f64, b: f64, c: f64, d: f64 }
var g1: s1 = s1 { a: 0 as c_uchar, b: 0 as c_uchar };
var g2: s2 = s2 { a: 0 as c_uchar, b: 0 as c_uchar };
var g4: s4 = s4 { a: 0 as c_ushort, b: 0 as c_ushort };
var g8: s8 = s8 { a: 0 as c_uint, b: 0 as c_uint };
var g16: s16 = s16 { a: 0 as c_ulonglong, b: 0 as c_ulonglong };
var g_f4: s_f4 = s_f4 { a: 0.0, b: 0.0, c: 0.0, d: 0.0 };
fn f1(x: i32) -> s1 {
    var l1: s1 = s1 { a: 0 as c_uchar, b: 0 as c_uchar };
    unsafe {
        l1 = g1;
    }
    var p1: ptr s1 = (&l1) as ptr s1;
    if (x == 0) {
        var r0: s1 = s1 { a: 0 as c_uchar, b: 0 as c_uchar };
        unsafe {
            r0 = g1;
        }
        return r0;
    } else if (x == 1) {
        return l1;
    }
    var r2: s1 = s1 { a: 0 as c_uchar, b: 0 as c_uchar };
    unsafe {
        r2 = *p1;
    }
    return r2;
}
fn f2(x: i32) -> s2 {
    var l2: s2 = s2 { a: 0 as c_uchar, b: 0 as c_uchar };
    unsafe {
        l2 = g2;
    }
    var p2: ptr s2 = (&l2) as ptr s2;
    if (x == 0) {
        var r0: s2 = s2 { a: 0 as c_uchar, b: 0 as c_uchar };
        unsafe {
            r0 = g2;
        }
        return r0;
    } else if (x == 1) {
        return l2;
    }
    var r2: s2 = s2 { a: 0 as c_uchar, b: 0 as c_uchar };
    unsafe {
        r2 = *p2;
    }
    return r2;
}
fn f4(x: i32) -> s4 {
    var l4: s4 = s4 { a: 0 as c_ushort, b: 0 as c_ushort };
    unsafe {
        l4 = g4;
    }
    var p4: ptr s4 = (&l4) as ptr s4;
    if (x == 0) {
        var r0: s4 = s4 { a: 0 as c_ushort, b: 0 as c_ushort };
        unsafe {
            r0 = g4;
        }
        return r0;
    } else if (x == 1) {
        return l4;
    }
    var r2: s4 = s4 { a: 0 as c_ushort, b: 0 as c_ushort };
    unsafe {
        r2 = *p4;
    }
    return r2;
}
fn f8(x: i32) -> s8 {
    var l8: s8 = s8 { a: 0 as c_uint, b: 0 as c_uint };
    unsafe {
        l8 = g8;
    }
    var p8: ptr s8 = (&l8) as ptr s8;
    if (x == 0) {
        var r0: s8 = s8 { a: 0 as c_uint, b: 0 as c_uint };
        unsafe {
            r0 = g8;
        }
        return r0;
    } else if (x == 1) {
        return l8;
    }
    var r2: s8 = s8 { a: 0 as c_uint, b: 0 as c_uint };
    unsafe {
        r2 = *p8;
    }
    return r2;
}
fn f_16(x: i32) -> s16 {
    var l16: s16 = s16 { a: 0 as c_ulonglong, b: 0 as c_ulonglong };
    unsafe {
        l16 = g16;
    }
    var p16: ptr s16 = (&l16) as ptr s16;
    if (x == 0) {
        var r0: s16 = s16 { a: 0 as c_ulonglong, b: 0 as c_ulonglong };
        unsafe {
            r0 = g16;
        }
        return r0;
    } else if (x == 1) {
        return l16;
    }
    var r2: s16 = s16 { a: 0 as c_ulonglong, b: 0 as c_ulonglong };
    unsafe {
        r2 = *p16;
    }
    return r2;
}
fn f_f4(x: i32) -> s_f4 {
    var l_f4: s_f4 = s_f4 { a: 0.0, b: 0.0, c: 0.0, d: 0.0 };
    unsafe {
        l_f4 = g_f4;
    }
    var pf4: ptr s_f4 = (&l_f4) as ptr s_f4;
    if (x == 0) {
        var r0: s_f4 = s_f4 { a: 0.0, b: 0.0, c: 0.0, d: 0.0 };
        unsafe {
            r0 = g_f4;
        }
        return r0;
    } else if (x == 1) {
        return l_f4;
    }
    var r2: s_f4 = s_f4 { a: 0.0, b: 0.0, c: 0.0, d: 0.0 };
    unsafe {
        r2 = *pf4;
    }
    return r2;
}
fn main() -> i32 {
    var a8: c_ulonglong = 0x12345678;
    var b8: c_ulonglong = 0x9abcdef0;
    var a16: c_ulonglong = 0x123456789abcdef0;
    var b16: c_ulonglong = 0xfedcba9876543210;
    unsafe {
        g1.a = 0x05 as c_uchar;
        g1.b = 0x0a as c_uchar;
        g2.a = 0x12 as c_uchar;
        g2.b = 0x34 as c_uchar;
        g4.a = 0x1245 as c_ushort;
        g4.b = 0x5678 as c_ushort;
        g8.a = a8 as c_uint;
        g8.b = b8 as c_uint;
        g16.a = a16;
        g16.b = b16;
        g_f4.a = 1.0;
        g_f4.b = 2.0;
        g_f4.c = 3.0;
        g_f4.d = 4.0;
    }
    var x: i32 = 0;
    while (true) {
        var l1: s1 = f1(x);
        io.printf("%02llx %02llx\n", l1.a as c_ulonglong, l1.b as c_ulonglong);
        var l2: s2 = f2(x);
        io.printf("%02llx %02llx\n", l2.a as c_ulonglong, l2.b as c_ulonglong);
        var l4: s4 = f4(x);
        io.printf("%02llx %02llx\n", l4.a as c_ulonglong, l4.b as c_ulonglong);
        var l8: s8 = f8(x);
        io.printf("%02llx %02llx\n", l8.a as c_ulonglong, l8.b as c_ulonglong);
        var l16: s16 = f_16(x);
        io.printf("%02llx %02llx\n", l16.a, l16.b);
        var l_f4: s_f4 = f_f4(x);
        io.printf("%.1f %.1f %.1f %.1f\n", l_f4.a, l_f4.b, l_f4.c, l_f4.d);
        x += 1;
        if (x > 2) {
            break;
        }
        io.printf("\n");
    }
    return 0;
}
