// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c11-printf-1.c
// tags: portable needs-libc c99
// c-note: dg-do compile -std=c11 -pedantic -Wformat: each C23 printf form
// (%b/%B and the %w8/%w16/%w32/%w64/%wf8/%wf16/%wf32/%wf64 width forms for
// d/i/u/o/x/X/n conversions) carries a dg-warning "C" in C11 pedantic mode.
// SafeC has no format checking and no preprocessor, so #include "format.h"
// is resolved by hand as in ok_c23-printf-1.sc: the int_leastN_t/
// uint_leastN_t/int_fastN_t/uint_fastN_t parameters take their x86-64 widths
// (least8/fast8 == char, least16 == short, least32 == int, least64/fast64 ==
// long long). Parameters named i32/u32 &c. are suffixed v (bare i32 is a
// type name, E308). printf is declared variadic in extern "C"; every format
// literal goes through a bound str var and raw_ptr(s) as ptr const c_char.
// The %n argument &i8 becomes (&i8v) as ptr c_schar. The checker does not
// validate format strings against variadic arguments, so the warned-about
// forms type-check as written. main is added (compile-only, no main).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
var fmt_0: str = "%b";
var fmt_1: str = "%B";
var fmt_2: str = "%w8d";
var fmt_3: str = "%w16d";
var fmt_4: str = "%w32d";
var fmt_5: str = "%w64d";
var fmt_6: str = "%wf8d";
var fmt_7: str = "%wf16d";
var fmt_8: str = "%wf32d";
var fmt_9: str = "%wf64d";
var fmt_10: str = "%w8u";
var fmt_11: str = "%w16u";
var fmt_12: str = "%w32u";
var fmt_13: str = "%w64u";
var fmt_14: str = "%wf8u";
var fmt_15: str = "%wf16u";
var fmt_16: str = "%wf32u";
var fmt_17: str = "%wf64u";
var fmt_18: str = "%w8i";
var fmt_19: str = "%w8o";
var fmt_20: str = "%w8x";
var fmt_21: str = "%w8X";
var fmt_22: str = "%w8n";
fn foo(i: i32, i8v: c_schar, i16v: c_short, i32v: i32, i64v: c_longlong, u8v: c_uchar, u16v: c_ushort, u32v: c_uint, u64v: c_ulonglong, if8v: c_schar, if16v: c_short, if32v: i32, if64v: c_longlong, uf8v: c_uchar, uf16v: c_ushort, uf32v: c_uint, uf64v: c_ulonglong) -> void {
    var r0: c_int = printf(raw_ptr(fmt_0) as ptr const c_char, i);
    var r1: c_int = printf(raw_ptr(fmt_1) as ptr const c_char, i);
    var r2: c_int = printf(raw_ptr(fmt_2) as ptr const c_char, i8v);
    var r3: c_int = printf(raw_ptr(fmt_3) as ptr const c_char, i16v);
    var r4: c_int = printf(raw_ptr(fmt_4) as ptr const c_char, i32v);
    var r5: c_int = printf(raw_ptr(fmt_5) as ptr const c_char, i64v);
    var r6: c_int = printf(raw_ptr(fmt_6) as ptr const c_char, if8v);
    var r7: c_int = printf(raw_ptr(fmt_7) as ptr const c_char, if16v);
    var r8: c_int = printf(raw_ptr(fmt_8) as ptr const c_char, if32v);
    var r9: c_int = printf(raw_ptr(fmt_9) as ptr const c_char, if64v);
    var r10: c_int = printf(raw_ptr(fmt_10) as ptr const c_char, u8v);
    var r11: c_int = printf(raw_ptr(fmt_11) as ptr const c_char, u16v);
    var r12: c_int = printf(raw_ptr(fmt_12) as ptr const c_char, u32v);
    var r13: c_int = printf(raw_ptr(fmt_13) as ptr const c_char, u64v);
    var r14: c_int = printf(raw_ptr(fmt_14) as ptr const c_char, uf8v);
    var r15: c_int = printf(raw_ptr(fmt_15) as ptr const c_char, uf16v);
    var r16: c_int = printf(raw_ptr(fmt_16) as ptr const c_char, uf32v);
    var r17: c_int = printf(raw_ptr(fmt_17) as ptr const c_char, uf64v);
    var r18: c_int = printf(raw_ptr(fmt_18) as ptr const c_char, i8v);
    var r19: c_int = printf(raw_ptr(fmt_19) as ptr const c_char, u8v);
    var r20: c_int = printf(raw_ptr(fmt_20) as ptr const c_char, u8v);
    var r21: c_int = printf(raw_ptr(fmt_21) as ptr const c_char, u8v);
    var r22: c_int = printf(raw_ptr(fmt_22) as ptr const c_char, (&i8v) as ptr c_schar);
    return;
}
fn main() -> i32 {
    return 0;
}
