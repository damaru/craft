// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020508-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the CHAR_VALUE..LL_VALUE macros are cast to their unsigned C types;
// c-note: the ROR/ROL macros become typed helper fns with the width taken
// c-note: from sizeof * CHAR_BIT; composite constants are built from
// c-note: 16-bit chunks because SafeC literals have no suffixes; shift2 is 64-4.
use libc = cinclude("stdlib.h");
fn ror_uc(a: c_uchar, b: i32) -> c_uchar {
    return (a >> b) | (a << (8 - b));
}
fn rol_uc(a: c_uchar, b: i32) -> c_uchar {
    return (a << b) | (a >> (8 - b));
}
fn ror_us(a: c_ushort, b: i32) -> c_ushort {
    return (a >> b) | (a << (16 - b));
}
fn rol_us(a: c_ushort, b: i32) -> c_ushort {
    return (a << b) | (a >> (16 - b));
}
fn ror_ui(a: c_uint, b: i32) -> c_uint {
    return (a >> b) | (a << (32 - b));
}
fn rol_ui(a: c_uint, b: i32) -> c_uint {
    return (a << b) | (a >> (32 - b));
}
fn ror_ul(a: c_ulong, b: i32) -> c_ulong {
    return (a >> b) | (a << (64 - b));
}
fn rol_ul(a: c_ulong, b: i32) -> c_ulong {
    return (a << b) | (a >> (64 - b));
}
fn ror_ull(a: c_ulonglong, b: i32) -> c_ulonglong {
    return (a >> b) | (a << (64 - b));
}
fn rol_ull(a: c_ulonglong, b: i32) -> c_ulonglong {
    return (a << b) | (a >> (64 - b));
}
const uc_val: c_uchar = 52 as c_uchar;
const us_val: c_ushort = 62004 as c_ushort;
const ui_val: c_uint = 62004 as c_uint;
const ul_val: c_ulong = ((((((((((0 as u64) << 16) + (0 as u64))) << 16) + (62004 as u64))) << 16) + (22136 as u64))) as c_ulong;
const ull_val: c_ulonglong = ((((((((((3875 as u64) << 16) + (17767 as u64))) << 16) + (35516 as u64))) << 16) + (57072 as u64))) as c_ulonglong;
const shift1: i32 = 4;
const shift2: i32 = 60;
fn main() -> i32 {
    if (ror_uc(uc_val, shift1) != ror_uc(uc_val, 4)) { libc.abort(); }
    if (ror_uc(uc_val, 4) != ror_uc(uc_val, 4)) { libc.abort(); }
    if (ror_us(us_val, shift1) != ror_us(us_val, 4)) { libc.abort(); }
    if (ror_us(us_val, 4) != ror_us(us_val, 4)) { libc.abort(); }
    if (ror_ui(ui_val, shift1) != ror_ui(ui_val, 4)) { libc.abort(); }
    if (ror_ui(ui_val, 4) != ror_ui(ui_val, 4)) { libc.abort(); }
    if (ror_ul(ul_val, shift1) != ror_ul(ul_val, 4)) { libc.abort(); }
    if (ror_ul(ul_val, 4) != ror_ul(ul_val, 4)) { libc.abort(); }
    if (ror_ul(ul_val, shift2) != ror_ul(ul_val, 60)) { libc.abort(); }
    if (ror_ul(ul_val, 60) != ror_ul(ul_val, 60)) { libc.abort(); }
    if (ror_ull(ull_val, shift1) != ror_ull(ull_val, 4)) { libc.abort(); }
    if (ror_ull(ull_val, 4) != ror_ull(ull_val, 4)) { libc.abort(); }
    if (ror_ull(ull_val, shift2) != ror_ull(ull_val, 60)) { libc.abort(); }
    if (ror_ull(ull_val, 60) != ror_ull(ull_val, 60)) { libc.abort(); }
    if (rol_uc(uc_val, shift1) != rol_uc(uc_val, 4)) { libc.abort(); }
    if (rol_uc(uc_val, 4) != rol_uc(uc_val, 4)) { libc.abort(); }
    if (rol_us(us_val, shift1) != rol_us(us_val, 4)) { libc.abort(); }
    if (rol_us(us_val, 4) != rol_us(us_val, 4)) { libc.abort(); }
    if (rol_ui(ui_val, shift1) != rol_ui(ui_val, 4)) { libc.abort(); }
    if (rol_ui(ui_val, 4) != rol_ui(ui_val, 4)) { libc.abort(); }
    if (rol_ul(ul_val, shift1) != rol_ul(ul_val, 4)) { libc.abort(); }
    if (rol_ul(ul_val, 4) != rol_ul(ul_val, 4)) { libc.abort(); }
    if (rol_ul(ul_val, shift2) != rol_ul(ul_val, 60)) { libc.abort(); }
    if (rol_ul(ul_val, 60) != rol_ul(ul_val, 60)) { libc.abort(); }
    if (rol_ull(ull_val, shift1) != rol_ull(ull_val, 4)) { libc.abort(); }
    if (rol_ull(ull_val, 4) != rol_ull(ull_val, 4)) { libc.abort(); }
    if (rol_ull(ull_val, shift2) != rol_ull(ull_val, 60)) { libc.abort(); }
    if (rol_ull(ull_val, 60) != rol_ull(ull_val, 60)) { libc.abort(); }
    libc.exit(0);
    return 0;
}
