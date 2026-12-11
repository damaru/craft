// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ext-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; the test checks the BSD
// c-note: %q and %Z length extensions, %L on integers, the syslog %m
// c-note: conversion with its flags/lengths/operand numbers, the glibc
// c-note: %I flag, and format checking of the _unlocked functions.
// c-note: SafeC has no format checking, so the warned-about forms
// c-note: type-check as written. #include "format.h" resolved by hand:
// c-note: quad_t/u_quad_t (llong/ullong) become c_longlong/
// c-note: c_ulonglong, wint_t is c_uint, wchar_t is c_int, and the
// c-note: _unlocked forms are declared in extern "C" with stdout a
// c-note: global of the opaque foreign type FILE (ok_builtin-1.sc).
extern "C" {
    type FILE;
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn fprintf_unlocked(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn printf_unlocked(fmt: ptr const c_char, ...) -> c_int;
}
var stdout: ptr FILE;
fn foo(q: c_longlong, uq: c_ulonglong, qn: ptr c_longlong, z: usize, zn: ptr usize, ll: c_longlong, ull: c_ulonglong, i: i32, u: c_uint, d: f64, s: ptr c_char, p: ptr void, ls: ptr c_int, lc: c_uint, n: ptr i32, l: c_long) -> void {
    var r0: c_int = printf("%qd%qi%qo%qu%qx%qX%qn", q, q, uq, uq, uq, uq, qn);
    var r1: c_int = printf("%qf", d);
    var r2: c_int = printf("%qF", d);
    var r3: c_int = printf("%qe", d);
    var r4: c_int = printf("%qE", d);
    var r5: c_int = printf("%qg", d);
    var r6: c_int = printf("%qG", d);
    var r7: c_int = printf("%qa", d);
    var r8: c_int = printf("%qA", d);
    var r9: c_int = printf("%qc", i);
    var r10: c_int = printf("%qs", s);
    var r11: c_int = printf("%qp", p);
    var r12: c_int = printf("%qC", lc);
    var r13: c_int = printf("%qS", ls);
    var r14: c_int = printf("%qm", i);
    var r15: c_int = printf("%Zd%Zi%Zo%Zu%Zx%ZX", z, z, z, z, z, z);
    var r16: c_int = printf("%Zn", zn);
    var r17: c_int = printf("%Zf", d);
    var r18: c_int = printf("%ZF", d);
    var r19: c_int = printf("%Ze", d);
    var r20: c_int = printf("%ZE", d);
    var r21: c_int = printf("%Zg", d);
    var r22: c_int = printf("%ZG", d);
    var r23: c_int = printf("%Za", d);
    var r24: c_int = printf("%ZA", d);
    var r25: c_int = printf("%Zc", i);
    var r26: c_int = printf("%Zs", s);
    var r27: c_int = printf("%Zp", p);
    var r28: c_int = printf("%ZC", lc);
    var r29: c_int = printf("%ZS", ls);
    var r30: c_int = printf("%Zm", i);
    var r31: c_int = printf("%Ld%Li%Lo%Lu%Lx%LX", ll, ll, ull, ull, ull, ull);
    var r32: c_int = printf("%m");
    var r33: c_int = printf("%3m");
    var r34: c_int = printf("%.4m");
    var r35: c_int = printf("%5.6m");
    var r36: c_int = printf("%*m", i);
    var r37: c_int = printf("%.*m", i);
    var r38: c_int = printf("%*.*m", i, i);
    var r39: c_int = printf("%3.*m", i);
    var r40: c_int = printf("%*.4m", i);
    var r41: c_int = printf("%-m");
    var r42: c_int = printf("%+m");
    var r43: c_int = printf("% m");
    var r44: c_int = printf("%#m");
    var r45: c_int = printf("%0m");
    var r46: c_int = printf("%'m");
    var r47: c_int = printf("%hm", i);
    var r48: c_int = printf("%hhm", i);
    var r49: c_int = printf("%lm", i);
    var r50: c_int = printf("%llm", i);
    var r51: c_int = printf("%jm", i);
    var r52: c_int = printf("%zm", i);
    var r53: c_int = printf("%tm", i);
    var r54: c_int = printf("%Lm", i);
    var r55: c_int = printf("%qm", i);
    var r56: c_int = printf("%Zm", i);
    var r57: c_int = printf("%2$ld%m%1$d", i, l);
    var r58: c_int = printf("%*2$.*1$m", i, i);
    var r59: c_int = printf("%1$*2$.*1$m", i, i);
    var r60: c_int = printf("%Id%Ii%Iu", i, i, u);
    var r61: c_int = printf("%Io", u);
    var r62: c_int = printf("%Ix", u);
    var r63: c_int = printf("%IX", u);
    var r64: c_int = printf("%In", n);
    var r65: c_int = printf("%If", d);
    var r66: c_int = printf("%IF", d);
    var r67: c_int = printf("%Ie", d);
    var r68: c_int = printf("%IE", d);
    var r69: c_int = printf("%Ig", d);
    var r70: c_int = printf("%IG", d);
    var r71: c_int = printf("%Ia", d);
    var r72: c_int = printf("%IA", d);
    var r73: c_int = printf("%Ic", i);
    var r74: c_int = printf("%Is", s);
    var r75: c_int = printf("%Ip", p);
    var r76: c_int = printf("%IC", lc);
    var r77: c_int = printf("%IS", ls);
    var r78: c_int = printf("%Im");
    var r79: c_int = fprintf_unlocked(stdout, "%d", i);
    var r80: c_int = fprintf_unlocked(stdout, "%ld", i);
    var r81: c_int = printf_unlocked("%d", i);
    var r82: c_int = printf_unlocked("%ld", i);
    return;
}
fn main() -> i32 {
    return 0;
}
