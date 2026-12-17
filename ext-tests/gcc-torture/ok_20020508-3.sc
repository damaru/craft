// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020508-3.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the CHAR_VALUE..LL_VALUE macros are cast to their signed C types;
// c-note: the ROR/ROL macros become typed helper fns with the width taken
// c-note: from sizeof * CHAR_BIT; composite constants are built from
// c-note: 16-bit chunks because SafeC literals have no suffixes; shift2 is 64-4.
use libc = cinclude("stdlib.h");
fn ror_c(a: c_char, b: i32) -> c_char {
    return (a >> b) | (a << (8 - b));
}
fn rol_c(a: c_char, b: i32) -> c_char {
    return (a << b) | (a >> (8 - b));
}
fn ror_s(a: c_short, b: i32) -> c_short {
    return (a >> b) | (a << (16 - b));
}
fn rol_s(a: c_short, b: i32) -> c_short {
    return (a << b) | (a >> (16 - b));
}
fn ror_i(a: i32, b: i32) -> i32 {
    return (a >> b) | (a << (32 - b));
}
fn rol_i(a: i32, b: i32) -> i32 {
    return (a << b) | (a >> (32 - b));
}
fn ror_l(a: c_long, b: i32) -> c_long {
    return (a >> b) | (a << (64 - b));
}
fn rol_l(a: c_long, b: i32) -> c_long {
    return (a << b) | (a >> (64 - b));
}
fn ror_ll(a: c_longlong, b: i32) -> c_longlong {
    return (a >> b) | (a << (64 - b));
}
fn rol_ll(a: c_longlong, b: i32) -> c_longlong {
    return (a << b) | (a >> (64 - b));
}
const c_val: c_char = 52 as c_char;
const s_val: c_short = 62004 as c_short;
const i_val: i32 = 62004 as i32;
const l_val: c_long = ((((((((((0 as u64) << 16) + (0 as u64))) << 16) + (62004 as u64))) << 16) + (22136 as u64))) as c_long;
const ll_val: c_longlong = ((((((((((3875 as u64) << 16) + (17767 as u64))) << 16) + (35516 as u64))) << 16) + (57072 as u64))) as c_longlong;
const shift1: i32 = 4;
const shift2: i32 = 60;
fn main() -> i32 {
    if (ror_c(c_val, shift1) != ror_c(c_val, 4)) { libc.abort(); }
    if (ror_c(c_val, 4) != ror_c(c_val, 4)) { libc.abort(); }
    if (ror_s(s_val, shift1) != ror_s(s_val, 4)) { libc.abort(); }
    if (ror_s(s_val, 4) != ror_s(s_val, 4)) { libc.abort(); }
    if (ror_i(i_val, shift1) != ror_i(i_val, 4)) { libc.abort(); }
    if (ror_i(i_val, 4) != ror_i(i_val, 4)) { libc.abort(); }
    if (ror_l(l_val, shift1) != ror_l(l_val, 4)) { libc.abort(); }
    if (ror_l(l_val, 4) != ror_l(l_val, 4)) { libc.abort(); }
    if (ror_l(l_val, shift2) != ror_l(l_val, 60)) { libc.abort(); }
    if (ror_l(l_val, 60) != ror_l(l_val, 60)) { libc.abort(); }
    if (ror_ll(ll_val, shift1) != ror_ll(ll_val, 4)) { libc.abort(); }
    if (ror_ll(ll_val, 4) != ror_ll(ll_val, 4)) { libc.abort(); }
    if (ror_ll(ll_val, shift2) != ror_ll(ll_val, 60)) { libc.abort(); }
    if (ror_ll(ll_val, 60) != ror_ll(ll_val, 60)) { libc.abort(); }
    if (rol_c(c_val, shift1) != rol_c(c_val, 4)) { libc.abort(); }
    if (rol_c(c_val, 4) != rol_c(c_val, 4)) { libc.abort(); }
    if (rol_s(s_val, shift1) != rol_s(s_val, 4)) { libc.abort(); }
    if (rol_s(s_val, 4) != rol_s(s_val, 4)) { libc.abort(); }
    if (rol_i(i_val, shift1) != rol_i(i_val, 4)) { libc.abort(); }
    if (rol_i(i_val, 4) != rol_i(i_val, 4)) { libc.abort(); }
    if (rol_l(l_val, shift1) != rol_l(l_val, 4)) { libc.abort(); }
    if (rol_l(l_val, 4) != rol_l(l_val, 4)) { libc.abort(); }
    if (rol_l(l_val, shift2) != rol_l(l_val, 60)) { libc.abort(); }
    if (rol_l(l_val, 60) != rol_l(l_val, 60)) { libc.abort(); }
    if (rol_ll(ll_val, shift1) != rol_ll(ll_val, 4)) { libc.abort(); }
    if (rol_ll(ll_val, 4) != rol_ll(ll_val, 4)) { libc.abort(); }
    if (rol_ll(ll_val, shift2) != rol_ll(ll_val, 60)) { libc.abort(); }
    if (rol_ll(ll_val, 60) != rol_ll(ll_val, 60)) { libc.abort(); }
    libc.exit(0);
    return 0;
}
