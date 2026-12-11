// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c99-scanf-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile on *-*-mingw* -std=iso9899:1999 -pedantic
// c-note: -Wformat; checks C99 scanf assignment suppression and widths,
// c-note: the %h/%hh/%l/%j/%z/%t/%L length-modifier constructions
// c-note: (valid, invalid and unsupported on MinGW), and every bare
// c-note: conversion. SafeC has no format checking and no preprocessor,
// c-note: so #include "format.h" (USE_SYSTEM_FORMATS) is resolved by
// c-note: hand (only scanf used): wchar_t is c_int (the 32-bit wide
// c-note: spelling of ok_c99-scanf-1.sc), signed_size_t/ptrdiff_t become
// c-note: isize, intmax_t/uintmax_t become c_longlong/c_ulonglong,
// c-note: unsigned_ptrdiff_t becomes usize, signed char */unsigned char
// c-note: * become ptr c_schar/ptr c_uchar, long double * becomes
// c-note: ptr f64, void ** becomes ptr ptr void, and the (short *)
// c-note: cast on %hc is dropped to the bare pointer (as in
// c-note: ok_c99-scanf-1.sc). The checker does not validate format
// c-note: strings against variadic arguments, so warned-about forms
// c-note: type-check as written. main is added (compile-only C file).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(ip: ptr i32, uip: ptr c_uint, hp: ptr c_short, uhp: ptr c_ushort, hhp: ptr c_schar, uhhp: ptr c_uchar, lp: ptr c_long, ulp: ptr c_ulong, fp: ptr f32, dp: ptr f64, ldp: ptr f64, s: ptr c_char, pp: ptr ptr void, n: ptr i32, llp: ptr c_longlong, ullp: ptr c_ulonglong, ls: ptr c_int, hn: ptr c_short, hhn: ptr c_schar, ln: ptr c_long, lln: ptr c_longlong, jp: ptr c_longlong, ujp: ptr c_ulonglong, jn: ptr c_longlong, zp: ptr usize, szp: ptr isize, zn: ptr isize, tp: ptr isize, utp: ptr usize, tn: ptr isize) -> void {
    var r0: c_int = scanf("%*d%*i%*o%*u%*x%*X%*e%*E%*f%*g%*G%*s%*[abc]%*c%*p");
    var r1: c_int = scanf("%*2d%*8s%*3c");
    var r2: c_int = scanf("%*n", n);
    var r3: c_int = scanf("%*hd");
    var r4: c_int = scanf("%2d%3i%4o%5u%6x%7X%10e%11E%12f%14g%15G%16s%3[abc]%4c%5p", ip, ip, uip, uip, uip, uip, fp, fp, fp, fp, fp, s, s, s, pp);
    var r5: c_int = scanf("%0d", ip);
    var r6: c_int = scanf("%3n", n);
    var r7: c_int = scanf("%hd%hi%ho%hu%hx%hX%hn", hp, hp, uhp, uhp, uhp, uhp, hn);
    var r8: c_int = scanf("%he", fp);
    var r9: c_int = scanf("%hE", fp);
    var r10: c_int = scanf("%hf", fp);
    var r11: c_int = scanf("%hg", fp);
    var r12: c_int = scanf("%hG", fp);
    var r13: c_int = scanf("%hs", hp);
    var r14: c_int = scanf("%h[ac]", s);
    var r15: c_int = scanf("%hc", s);
    var r16: c_int = scanf("%hp", pp);
    var r17: c_int = scanf("%hhd", hhp);
    var r18: c_int = scanf("%ld%li%lo%lu%lx%lX%ln", lp, lp, ulp, ulp, ulp, ulp, ln);
    var r19: c_int = scanf("%le%lE%lf%lg%lG", dp, dp, dp, dp, dp);
    var r20: c_int = scanf("%lp", pp);
    var r21: c_int = scanf("%ls", ls);
    var r22: c_int = scanf("%l[ac]", ls);
    var r23: c_int = scanf("%lc", ls);
    var r24: c_int = scanf("%jd", jp);
    var r25: c_int = scanf("%zd", zp);
    var r26: c_int = scanf("%td", tp);
    var r27: c_int = scanf("%Lf", llp);
    var r28: c_int = scanf("%d%i%o%u%x%X%e%E%f%g%G%s%[abc]%c%p%n%%", ip, ip, uip, uip, uip, uip, fp, fp, fp, fp, fp, s, s, s, pp, n);
    return;
}
fn main() -> i32 {
    return 0;
}
