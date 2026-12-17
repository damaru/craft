// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020510-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: limits.h bounds are expanded; comparisons convert the promoted
// c-note: unsigned operands explicitly; large bounds are built with shifts.
use libc = cinclude("stdlib.h");
fn testc(c: c_uchar, ok: i32) -> void {
    if (c >= (1 as c_uchar) && c <= (127 as c_uchar)) {
        if (ok == 0) {
            libc.abort();
        }
    } else {
        if (ok != 0) {
            libc.abort();
        }
    }
}
fn tests(s: c_ushort, ok: i32) -> void {
    if ((s as i32) >= 1 && (s as i32) <= 32767) {
        if (ok == 0) {
            libc.abort();
        }
    } else {
        if (ok != 0) {
            libc.abort();
        }
    }
}
fn testi(i: c_uint, ok: i32) -> void {
    if (i >= (1 as c_uint) && i <= (2147483647 as c_uint)) {
        if (ok == 0) {
            libc.abort();
        }
    } else {
        if (ok != 0) {
            libc.abort();
        }
    }
}
fn testl(l: c_ulong, ok: i32) -> void {
    if (l >= (1 as c_ulong) && l <= ((((0 - 1) as u64) >> 1) as c_ulong)) {
        if (ok == 0) {
            libc.abort();
        }
    } else {
        if (ok != 0) {
            libc.abort();
        }
    }
}
fn main() -> i32 {
    testc(0 as c_uchar, 0);
    testc(1 as c_uchar, 1);
    testc(127 as c_uchar, 1);
    testc(128 as c_uchar, 0);
    testc(255 as c_uchar, 0);
    tests(0 as c_ushort, 0);
    tests(1 as c_ushort, 1);
    tests(32767 as c_ushort, 1);
    tests(32768 as c_ushort, 0);
    tests(65535 as c_ushort, 0);
    testi(0 as c_uint, 0);
    testi(1 as c_uint, 1);
    testi(2147483647 as c_uint, 1);
    testi((1 as c_uint) << 31, 0);
    testi((0 - 1) as c_uint, 0);
    testl(0 as c_ulong, 0);
    testl(1 as c_ulong, 1);
    testl(((((0 - 1) as u64) >> 1)) as c_ulong, 1);
    testl((1 as c_ulong) << 63, 0);
    testl((((0 - 1) as u64)) as c_ulong, 0);
    return 0;
}
