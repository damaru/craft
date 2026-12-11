// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c11-scanf-1.c
// tags: portable needs-libc c99
// c-note: dg-do compile -std=c11 -pedantic -Wformat: each C23 scanf form
// (%b and the %w8/%w16/%w32/%w64/%wf8/%wf16/%wf32/%wf64 width forms for
// d/u/i/o/x/X/n conversions) carries a dg-warning "C" in C11 pedantic mode.
// SafeC has no format checking and no preprocessor, so #include "format.h"
// is resolved by hand as in ok_c23-scanf-1.sc: the least/fast pointer
// parameters take their x86-64 widths (least8/fast8 == char, least16 ==
// short, least32 == int, least64/fast64 == long long). Pointer parameters
// named i32/u32 &c. are suffixed p (bare i32 is a type name, E308). scanf
// is declared variadic in extern "C"; every format literal goes through a
// bound str var and raw_ptr(s) as ptr const c_char. The checker does not
// validate format strings against variadic arguments, so the warned-about
// forms type-check as written. main is added (compile-only, no main).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
var fmt_0: str = "%b";
var fmt_1: str = "%w8d";
var fmt_2: str = "%w16d";
var fmt_3: str = "%w32d";
var fmt_4: str = "%w64d";
var fmt_5: str = "%wf8d";
var fmt_6: str = "%wf16d";
var fmt_7: str = "%wf32d";
var fmt_8: str = "%wf64d";
var fmt_9: str = "%w8u";
var fmt_10: str = "%w16u";
var fmt_11: str = "%w32u";
var fmt_12: str = "%w64u";
var fmt_13: str = "%wf8u";
var fmt_14: str = "%wf16u";
var fmt_15: str = "%wf32u";
var fmt_16: str = "%wf64u";
var fmt_17: str = "%w8i";
var fmt_18: str = "%w8o";
var fmt_19: str = "%w8x";
var fmt_20: str = "%w8X";
var fmt_21: str = "%w8n";
fn foo(uip: ptr c_uint, i8p: ptr c_schar, i16p: ptr c_short, i32p: ptr i32, i64p: ptr c_longlong, u8p: ptr c_uchar, u16p: ptr c_ushort, u32p: ptr c_uint, u64p: ptr c_ulonglong, if8p: ptr c_schar, if16p: ptr c_short, if32p: ptr i32, if64p: ptr c_longlong, uf8p: ptr c_uchar, uf16p: ptr c_ushort, uf32p: ptr c_uint, uf64p: ptr c_ulonglong) -> void {
    var r0: c_int = scanf(raw_ptr(fmt_0) as ptr const c_char, uip);
    var r1: c_int = scanf(raw_ptr(fmt_1) as ptr const c_char, i8p);
    var r2: c_int = scanf(raw_ptr(fmt_2) as ptr const c_char, i16p);
    var r3: c_int = scanf(raw_ptr(fmt_3) as ptr const c_char, i32p);
    var r4: c_int = scanf(raw_ptr(fmt_4) as ptr const c_char, i64p);
    var r5: c_int = scanf(raw_ptr(fmt_5) as ptr const c_char, if8p);
    var r6: c_int = scanf(raw_ptr(fmt_6) as ptr const c_char, if16p);
    var r7: c_int = scanf(raw_ptr(fmt_7) as ptr const c_char, if32p);
    var r8: c_int = scanf(raw_ptr(fmt_8) as ptr const c_char, if64p);
    var r9: c_int = scanf(raw_ptr(fmt_9) as ptr const c_char, u8p);
    var r10: c_int = scanf(raw_ptr(fmt_10) as ptr const c_char, u16p);
    var r11: c_int = scanf(raw_ptr(fmt_11) as ptr const c_char, u32p);
    var r12: c_int = scanf(raw_ptr(fmt_12) as ptr const c_char, u64p);
    var r13: c_int = scanf(raw_ptr(fmt_13) as ptr const c_char, uf8p);
    var r14: c_int = scanf(raw_ptr(fmt_14) as ptr const c_char, uf16p);
    var r15: c_int = scanf(raw_ptr(fmt_15) as ptr const c_char, uf32p);
    var r16: c_int = scanf(raw_ptr(fmt_16) as ptr const c_char, uf64p);
    var r17: c_int = scanf(raw_ptr(fmt_17) as ptr const c_char, i8p);
    var r18: c_int = scanf(raw_ptr(fmt_18) as ptr const c_char, u8p);
    var r19: c_int = scanf(raw_ptr(fmt_19) as ptr const c_char, u8p);
    var r20: c_int = scanf(raw_ptr(fmt_20) as ptr const c_char, u8p);
    var r21: c_int = scanf(raw_ptr(fmt_21) as ptr const c_char, i8p);
    return;
}
fn main() -> i32 {
    return 0;
}
