// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr40386.c
// tags: portable c89 needs-libc needs-cpp
// c-note: ROR/ROL macros and CHAR_BIT/SHIFT1/SHIFT2 are expanded by
// c-note: hand: SHIFT2 folds to 60 (sizeof(long long)*8-4, LP64).
// c-note: Per-type helpers ror8/rol8, ror16/rol16, ror32/rol32,
// c-note: ror64/rol64 return the rotated value zero-extended in i32
// c-note: (8/16/32-bit types) or c_ulonglong (l/ll), computing in the
// c-note: promoted type; both sides of each C comparison use the same
// c-note: helper, so the equality checks are preserved. The large
// c-note: LONG/LL constants are composed through u32/u64 locals
// c-note: (E313) and cast; CHAR_VALUE etc. are const items built the
// c-note: same way. Globals c/s/i/l/ll are never written, so const.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const cv0: u32 = 0xf234;
const lv0: u32 = 0xf2345678;
const llv0: u64 = 0xf2345678abcdef0;
const CHAR_VALUE: c_char = cv0 as c_char;
const SHORT_VALUE: c_short = cv0 as c_short;
const INT_VALUE: i32 = cv0 as i32;
const LONG_VALUE: c_long = (lv0 as u64) as c_long;
const LL_VALUE: c_longlong = llv0 as c_longlong;
const c_g: c_char = CHAR_VALUE;
const s_g: c_short = SHORT_VALUE;
const i_g: i32 = INT_VALUE;
const l_g: c_long = LONG_VALUE;
const ll_g: c_longlong = LL_VALUE;
const shift1: i32 = 4;
const shift2: i32 = 60;
fn ror8(v: c_char, n: i32) -> i32 {
    var u: i32 = (v as c_uchar) as i32;
    return ((u >> n) | ((u << (8 - n)) & 255)) & 255;
}
fn rol8(v: c_char, n: i32) -> i32 {
    var u: i32 = (v as c_uchar) as i32;
    return (((u << n) & 255) | (u >> (8 - n))) & 255;
}
fn ror16(v: c_short, n: i32) -> i32 {
    var u: i32 = (v as c_ushort) as i32;
    return ((u >> n) | ((u << (16 - n)) & 65535)) & 65535;
}
fn rol16(v: c_short, n: i32) -> i32 {
    var u: i32 = (v as c_ushort) as i32;
    return (((u << n) & 65535) | (u >> (16 - n))) & 65535;
}
fn ror32(v: i32, n: i32) -> i32 {
    var u: i32 = v;
    return (u >> n) | (u << (32 - n));
}
fn rol32(v: i32, n: i32) -> i32 {
    var u: i32 = v;
    return (u << n) | (u >> (32 - n));
}
fn ror64(v: c_ulonglong, n: i32) -> c_ulonglong {
    var u: c_ulonglong = v;
    return (u >> (n as c_ulonglong)) | (u << ((64 - n) as c_ulonglong));
}
fn rol64(v: c_ulonglong, n: i32) -> c_ulonglong {
    var u: c_ulonglong = v;
    return (u << (n as c_ulonglong)) | (u >> ((64 - n) as c_ulonglong));
}
fn main() -> i32 {
    if (ror8(c_g, shift1) != ror8(CHAR_VALUE, shift1)) { abort(); }
    if (ror8(c_g, shift1) != ror8(CHAR_VALUE, shift1)) { abort(); }
    if (ror16(s_g, shift1) != ror16(SHORT_VALUE, shift1)) { abort(); }
    if (ror16(s_g, shift1) != ror16(SHORT_VALUE, shift1)) { abort(); }
    if (ror32(i_g, shift1) != ror32(INT_VALUE, shift1)) { abort(); }
    if (ror32(i_g, shift1) != ror32(INT_VALUE, shift1)) { abort(); }
    if (ror64(l_g as c_ulonglong, shift1) != ror64(LONG_VALUE as c_ulonglong, shift1)) { abort(); }
    if (ror64(l_g as c_ulonglong, shift1) != ror64(LONG_VALUE as c_ulonglong, shift1)) { abort(); }
    if (ror64(ll_g as c_ulonglong, shift1) != ror64(LL_VALUE as c_ulonglong, shift1)) { abort(); }
    if (ror64(ll_g as c_ulonglong, shift1) != ror64(LL_VALUE as c_ulonglong, shift1)) { abort(); }
    if (ror64(ll_g as c_ulonglong, shift2) != ror64(LL_VALUE as c_ulonglong, shift2)) { abort(); }
    if (ror64(ll_g as c_ulonglong, shift2) != ror64(LL_VALUE as c_ulonglong, shift2)) { abort(); }
    if (rol8(c_g, shift1) != rol8(CHAR_VALUE, shift1)) { abort(); }
    if (rol8(c_g, shift1) != rol8(CHAR_VALUE, shift1)) { abort(); }
    if (rol16(s_g, shift1) != rol16(SHORT_VALUE, shift1)) { abort(); }
    if (rol16(s_g, shift1) != rol16(SHORT_VALUE, shift1)) { abort(); }
    if (rol32(i_g, shift1) != rol32(INT_VALUE, shift1)) { abort(); }
    if (rol32(i_g, shift1) != rol32(INT_VALUE, shift1)) { abort(); }
    if (rol64(l_g as c_ulonglong, shift1) != rol64(LONG_VALUE as c_ulonglong, shift1)) { abort(); }
    if (rol64(l_g as c_ulonglong, shift1) != rol64(LONG_VALUE as c_ulonglong, shift1)) { abort(); }
    if (rol64(ll_g as c_ulonglong, shift1) != rol64(LL_VALUE as c_ulonglong, shift1)) { abort(); }
    if (rol64(ll_g as c_ulonglong, shift1) != rol64(LL_VALUE as c_ulonglong, shift1)) { abort(); }
    if (rol64(ll_g as c_ulonglong, shift2) != rol64(LL_VALUE as c_ulonglong, shift2)) { abort(); }
    if (rol64(ll_g as c_ulonglong, shift2) != rol64(LL_VALUE as c_ulonglong, shift2)) { abort(); }
    exit(0);
    return 0;
}
