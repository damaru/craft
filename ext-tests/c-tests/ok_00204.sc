// source: refs/c-testsuite/tests/single-exec/00204.c
// tags: portable c89 needs-libc needs-cpp
// review: fixed ret/myprintf printed every HFA field where C printed only a and c/d
// c-note: C keeps the struct tag and the variable in separate namespaces
// (struct s1 ... s1), SafeC has one, so the types are S1..S17 and
// Hfa11..Hfa34 and the variables keep the C names; long double has no
// SafeC spelling and becomes f64, so %.1Lf prints as %.1f; the char
// array initialisers spell the bytes, [48, ..] zero-filling like C's
// { "0" } whose NUL does not fit; myprintf cannot be variadic (SafeC
// run-time functions have no ... parameters), so it takes six ptr void
// parameters holding the struct addresses; a call that passes fewer
// pads with dn, a null-annotated ptr void, because a bare null argument
// aborts the checker (E399); a ps array with an index replaces
// va_start/va_arg; the
// format is a str parameter converted with raw_ptr because a literal
// does not coerce to a ptr const c_char parameter of a SafeC fn; the
// C match helper is match_str because match is a SafeC keyword;
// uint32_t/uint64_t/int32_t/int64_t are u32/u64/i32/i64 and the
// negative values in the unsigned helpers are 0 - N as in C; the
// helper results convert with as at the pll boundary
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn putchar(c: c_int) -> c_int;
}
struct S1 { x: [1]c_char }
struct S2 { x: [2]c_char }
struct S3 { x: [3]c_char }
struct S4 { x: [4]c_char }
struct S5 { x: [5]c_char }
struct S6 { x: [6]c_char }
struct S7 { x: [7]c_char }
struct S8 { x: [8]c_char }
struct S9 { x: [9]c_char }
struct S10 { x: [10]c_char }
struct S11 { x: [11]c_char }
struct S12 { x: [12]c_char }
struct S13 { x: [13]c_char }
struct S14 { x: [14]c_char }
struct S15 { x: [15]c_char }
struct S16 { x: [16]c_char }
struct S17 { x: [17]c_char }
struct Hfa11 { a: f32 }
struct Hfa12 { a: f32, b: f32 }
struct Hfa13 { a: f32, b: f32, c: f32 }
struct Hfa14 { a: f32, b: f32, c: f32, d: f32 }
struct Hfa21 { a: f64 }
struct Hfa22 { a: f64, b: f64 }
struct Hfa23 { a: f64, b: f64, c: f64 }
struct Hfa24 { a: f64, b: f64, c: f64, d: f64 }
struct Hfa31 { a: f64 }
struct Hfa32 { a: f64, b: f64 }
struct Hfa33 { a: f64, b: f64, c: f64 }
struct Hfa34 { a: f64, b: f64, c: f64, d: f64 }

var s1: S1 = S1 { x: [48, ..] };
var s2: S2 = S2 { x: [49, 50, ..] };
var s3: S3 = S3 { x: [51, 52, 53, ..] };
var s4: S4 = S4 { x: [54, 55, 56, 57, ..] };
var s5: S5 = S5 { x: [97, 98, 99, 100, 101, ..] };
var s6: S6 = S6 { x: [102, 103, 104, 105, 106, 107, ..] };
var s7: S7 = S7 { x: [108, 109, 110, 111, 112, 113, 114, ..] };
var s8: S8 = S8 { x: [115, 116, 117, 118, 119, 120, 121, 122, ..] };
var s9: S9 = S9 { x: [65, 66, 67, 68, 69, 70, 71, 72, 73, ..] };
var s10: S10 = S10 { x: [74, 75, 76, 77, 78, 79, 80, 81, 82, 83, ..] };
var s11: S11 = S11 { x: [84, 85, 86, 87, 88, 89, 90, 48, 49, 50, 51, ..] };
var s12: S12 = S12 { x: [52, 53, 54, 55, 56, 57, 97, 98, 99, 100, 101, 102, ..] };
var s13: S13 = S13 { x: [103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, ..] };
var s14: S14 = S14 { x: [116, 117, 118, 119, 120, 121, 122, 65, 66, 67, 68, 69, 70, 71, ..] };
var s15: S15 = S15 { x: [72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, ..] };
var s16: S16 = S16 { x: [87, 88, 89, 90, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 97, 98, ..] };
var s17: S17 = S17 { x: [99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, ..] };
var hfa11: Hfa11 = Hfa11 { a: 11.1 };
var hfa12: Hfa12 = Hfa12 { a: 12.1, b: 12.2 };
var hfa13: Hfa13 = Hfa13 { a: 13.1, b: 13.2, c: 13.3 };
var hfa14: Hfa14 = Hfa14 { a: 14.1, b: 14.2, c: 14.3, d: 14.4 };
var hfa21: Hfa21 = Hfa21 { a: 21.1 };
var hfa22: Hfa22 = Hfa22 { a: 22.1, b: 22.2 };
var hfa23: Hfa23 = Hfa23 { a: 23.1, b: 23.2, c: 23.3 };
var hfa24: Hfa24 = Hfa24 { a: 24.1, b: 24.2, c: 24.3, d: 24.4 };
var hfa31: Hfa31 = Hfa31 { a: 31.1 };
var hfa32: Hfa32 = Hfa32 { a: 32.1, b: 32.2 };
var hfa33: Hfa33 = Hfa33 { a: 33.1, b: 33.2, c: 33.3 };
var hfa34: Hfa34 = Hfa34 { a: 34.1, b: 34.2, c: 34.3, d: 34.4 };

fn fa_s1(a: S1) -> void { unsafe {
    var r: c_int = printf("%.1s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s2(a: S2) -> void { unsafe {
    var r: c_int = printf("%.2s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s3(a: S3) -> void { unsafe {
    var r: c_int = printf("%.3s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s4(a: S4) -> void { unsafe {
    var r: c_int = printf("%.4s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s5(a: S5) -> void { unsafe {
    var r: c_int = printf("%.5s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s6(a: S6) -> void { unsafe {
    var r: c_int = printf("%.6s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s7(a: S7) -> void { unsafe {
    var r: c_int = printf("%.7s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s8(a: S8) -> void { unsafe {
    var r: c_int = printf("%.8s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s9(a: S9) -> void { unsafe {
    var r: c_int = printf("%.9s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s10(a: S10) -> void { unsafe {
    var r: c_int = printf("%.10s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s11(a: S11) -> void { unsafe {
    var r: c_int = printf("%.11s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s12(a: S12) -> void { unsafe {
    var r: c_int = printf("%.12s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s13(a: S13) -> void { unsafe {
    var r: c_int = printf("%.13s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s14(a: S14) -> void { unsafe {
    var r: c_int = printf("%.14s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s15(a: S15) -> void { unsafe {
    var r: c_int = printf("%.15s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s16(a: S16) -> void { unsafe {
    var r: c_int = printf("%.16s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_s17(a: S17) -> void { unsafe {
    var r: c_int = printf("%.17s\n", raw_ptr(a.x) as ptr const c_char);
} }
fn fa_hfa11(a: Hfa11) -> void { unsafe {
    var r: c_int = printf("%.1f\n", a.a);
} }
fn fa_hfa12(a: Hfa12) -> void { unsafe {
    var r: c_int = printf("%.1f %.1f\n", a.a, a.a);
} }
fn fa_hfa13(a: Hfa13) -> void { unsafe {
    var r: c_int = printf("%.1f %.1f %.1f\n", a.a, a.b, a.c);
} }
fn fa_hfa14(a: Hfa14) -> void { unsafe {
    var r: c_int = printf("%.1f %.1f %.1f %.1f\n", a.a, a.b, a.c, a.d);
} }
fn fa_hfa21(a: Hfa21) -> void { unsafe {
    var r: c_int = printf("%.1f\n", a.a);
} }
fn fa_hfa22(a: Hfa22) -> void { unsafe {
    var r: c_int = printf("%.1f %.1f\n", a.a, a.a);
} }
fn fa_hfa23(a: Hfa23) -> void { unsafe {
    var r: c_int = printf("%.1f %.1f %.1f\n", a.a, a.b, a.c);
} }
fn fa_hfa24(a: Hfa24) -> void { unsafe {
    var r: c_int = printf("%.1f %.1f %.1f %.1f\n", a.a, a.b, a.c, a.d);
} }
fn fa_hfa31(a: Hfa31) -> void { unsafe {
    var r: c_int = printf("%.1Lf\n", a.a);
} }
fn fa_hfa32(a: Hfa32) -> void { unsafe {
    var r: c_int = printf("%.1Lf %.1Lf\n", a.a, a.a);
} }
fn fa_hfa33(a: Hfa33) -> void { unsafe {
    var r: c_int = printf("%.1Lf %.1Lf %.1Lf\n", a.a, a.b, a.c);
} }
fn fa_hfa34(a: Hfa34) -> void { unsafe {
    var r: c_int = printf("%.1Lf %.1Lf %.1Lf %.1Lf\n", a.a, a.b, a.c, a.d);
} }
fn fa1(a: S8, b: S9, c: S10, d: S11, e: S12, f: S13) -> void { unsafe {
    var r: c_int = printf("%.3s %.3s %.3s %.3s %.3s %.3s\n", raw_ptr(a.x) as ptr const c_char, raw_ptr(b.x) as ptr const c_char, raw_ptr(c.x) as ptr const c_char, raw_ptr(d.x) as ptr const c_char, raw_ptr(e.x) as ptr const c_char, raw_ptr(f.x) as ptr const c_char);
} }
fn fa2(a: S9, b: S10, c: S11, d: S12, e: S13, f: S14) -> void { unsafe {
    var r: c_int = printf("%.3s %.3s %.3s %.3s %.3s %.3s\n", raw_ptr(a.x) as ptr const c_char, raw_ptr(b.x) as ptr const c_char, raw_ptr(c.x) as ptr const c_char, raw_ptr(d.x) as ptr const c_char, raw_ptr(e.x) as ptr const c_char, raw_ptr(f.x) as ptr const c_char);
} }
fn fa3(a: Hfa14, b: Hfa23, c: Hfa32) -> void { unsafe {
    var r: c_int = printf("%.1f %.1f %.1f %.1f %.1Lf %.1Lf\n", a.a, a.d, b.a, b.c, c.a, c.b);
} }
fn fa4(a: S1, b: Hfa14, c: S2, d: Hfa24, e: S3, f: Hfa34) -> void { unsafe {
    var r: c_int = printf("%.1s %.1f %.1f %.2s %.1f %.1f %.3s %.1Lf %.1Lf\n", raw_ptr(a.x) as ptr const c_char, b.a, b.d, raw_ptr(c.x) as ptr const c_char, d.a, d.d, raw_ptr(e.x) as ptr const c_char, f.a, f.d);
} }
fn arg() -> void { unsafe {
    var r: c_int = printf("Arguments:\n");
    fa_s1(s1);
    fa_s2(s2);
    fa_s3(s3);
    fa_s4(s4);
    fa_s5(s5);
    fa_s6(s6);
    fa_s7(s7);
    fa_s8(s8);
    fa_s9(s9);
    fa_s10(s10);
    fa_s11(s11);
    fa_s12(s12);
    fa_s13(s13);
    fa_s14(s14);
    fa_s15(s15);
    fa_s16(s16);
    fa_s17(s17);
    fa_hfa11(hfa11);
    fa_hfa12(hfa12);
    fa_hfa13(hfa13);
    fa_hfa14(hfa14);
    fa_hfa21(hfa21);
    fa_hfa22(hfa22);
    fa_hfa23(hfa23);
    fa_hfa24(hfa24);
    fa_hfa31(hfa31);
    fa_hfa32(hfa32);
    fa_hfa33(hfa33);
    fa_hfa34(hfa34);
    fa1(s8, s9, s10, s11, s12, s13);
    fa2(s9, s10, s11, s12, s13, s14);
    fa3(hfa14, hfa23, hfa32);
    fa4(s1, hfa14, s2, hfa24, s3, hfa34);
} }
fn fr_s1() -> S1 { unsafe {
    return s1;
} }
fn fr_s2() -> S2 { unsafe {
    return s2;
} }
fn fr_s3() -> S3 { unsafe {
    return s3;
} }
fn fr_s4() -> S4 { unsafe {
    return s4;
} }
fn fr_s5() -> S5 { unsafe {
    return s5;
} }
fn fr_s6() -> S6 { unsafe {
    return s6;
} }
fn fr_s7() -> S7 { unsafe {
    return s7;
} }
fn fr_s8() -> S8 { unsafe {
    return s8;
} }
fn fr_s9() -> S9 { unsafe {
    return s9;
} }
fn fr_s10() -> S10 { unsafe {
    return s10;
} }
fn fr_s11() -> S11 { unsafe {
    return s11;
} }
fn fr_s12() -> S12 { unsafe {
    return s12;
} }
fn fr_s13() -> S13 { unsafe {
    return s13;
} }
fn fr_s14() -> S14 { unsafe {
    return s14;
} }
fn fr_s15() -> S15 { unsafe {
    return s15;
} }
fn fr_s16() -> S16 { unsafe {
    return s16;
} }
fn fr_s17() -> S17 { unsafe {
    return s17;
} }
fn fr_hfa11() -> Hfa11 { unsafe {
    return hfa11;
} }
fn fr_hfa12() -> Hfa12 { unsafe {
    return hfa12;
} }
fn fr_hfa13() -> Hfa13 { unsafe {
    return hfa13;
} }
fn fr_hfa14() -> Hfa14 { unsafe {
    return hfa14;
} }
fn fr_hfa21() -> Hfa21 { unsafe {
    return hfa21;
} }
fn fr_hfa22() -> Hfa22 { unsafe {
    return hfa22;
} }
fn fr_hfa23() -> Hfa23 { unsafe {
    return hfa23;
} }
fn fr_hfa24() -> Hfa24 { unsafe {
    return hfa24;
} }
fn fr_hfa31() -> Hfa31 { unsafe {
    return hfa31;
} }
fn fr_hfa32() -> Hfa32 { unsafe {
    return hfa32;
} }
fn fr_hfa33() -> Hfa33 { unsafe {
    return hfa33;
} }
fn fr_hfa34() -> Hfa34 { unsafe {
    return hfa34;
} }
fn ret() -> void { unsafe {
    var t1: S1 = fr_s1();
    var t2: S2 = fr_s2();
    var t3: S3 = fr_s3();
    var t4: S4 = fr_s4();
    var t5: S5 = fr_s5();
    var t6: S6 = fr_s6();
    var t7: S7 = fr_s7();
    var t8: S8 = fr_s8();
    var t9: S9 = fr_s9();
    var t10: S10 = fr_s10();
    var t11: S11 = fr_s11();
    var t12: S12 = fr_s12();
    var t13: S13 = fr_s13();
    var t14: S14 = fr_s14();
    var t15: S15 = fr_s15();
    var t16: S16 = fr_s16();
    var t17: S17 = fr_s17();
    var r: c_int = printf("Return values:\n");
    var r1: c_int = printf("%.1s\n", raw_ptr(t1.x) as ptr const c_char);
    var r2: c_int = printf("%.2s\n", raw_ptr(t2.x) as ptr const c_char);
    var r3: c_int = printf("%.3s\n", raw_ptr(t3.x) as ptr const c_char);
    var r4: c_int = printf("%.4s\n", raw_ptr(t4.x) as ptr const c_char);
    var r5: c_int = printf("%.5s\n", raw_ptr(t5.x) as ptr const c_char);
    var r6: c_int = printf("%.6s\n", raw_ptr(t6.x) as ptr const c_char);
    var r7: c_int = printf("%.7s\n", raw_ptr(t7.x) as ptr const c_char);
    var r8: c_int = printf("%.8s\n", raw_ptr(t8.x) as ptr const c_char);
    var r9: c_int = printf("%.9s\n", raw_ptr(t9.x) as ptr const c_char);
    var r10: c_int = printf("%.10s\n", raw_ptr(t10.x) as ptr const c_char);
    var r11: c_int = printf("%.11s\n", raw_ptr(t11.x) as ptr const c_char);
    var r12: c_int = printf("%.12s\n", raw_ptr(t12.x) as ptr const c_char);
    var r13: c_int = printf("%.13s\n", raw_ptr(t13.x) as ptr const c_char);
    var r14: c_int = printf("%.14s\n", raw_ptr(t14.x) as ptr const c_char);
    var r15: c_int = printf("%.15s\n", raw_ptr(t15.x) as ptr const c_char);
    var r16: c_int = printf("%.16s\n", raw_ptr(t16.x) as ptr const c_char);
    var r17: c_int = printf("%.17s\n", raw_ptr(t17.x) as ptr const c_char);
    var rr11: c_int = printf("%.1f\n", fr_hfa11().a);
    var rr12: c_int = printf("%.1f %.1f\n", fr_hfa12().a, fr_hfa12().b);
    var rr13: c_int = printf("%.1f %.1f\n", fr_hfa13().a, fr_hfa13().c);
    var rr14: c_int = printf("%.1f %.1f\n", fr_hfa14().a, fr_hfa14().d);
    var rr21: c_int = printf("%.1f\n", fr_hfa21().a);
    var rr22: c_int = printf("%.1f %.1f\n", fr_hfa22().a, fr_hfa22().b);
    var rr23: c_int = printf("%.1f %.1f\n", fr_hfa23().a, fr_hfa23().c);
    var rr24: c_int = printf("%.1f %.1f\n", fr_hfa24().a, fr_hfa24().d);
    var rr31: c_int = printf("%.1Lf\n", fr_hfa31().a);
    var rr32: c_int = printf("%.1Lf %.1Lf\n", fr_hfa32().a, fr_hfa32().b);
    var rr33: c_int = printf("%.1Lf %.1Lf\n", fr_hfa33().a, fr_hfa33().c);
    var rr34: c_int = printf("%.1Lf %.1Lf\n", fr_hfa34().a, fr_hfa34().d);
} }
fn match_str(var s: ptr (ptr const c_char), f: str) -> i32 { unsafe {
    var fp: ptr const c_char = raw_ptr(f) as ptr const c_char;
    var p: ptr const c_char = *s;
    while (*fp != 0 && *fp == *p) {
        fp = fp + 1;
        p = p + 1;
    }
    if (*fp == 0) {
        *s = p - 1;
        return 1;
    }
    return 0;
} }
fn myprintf(format: str, a1: ptr void, a2: ptr void, a3: ptr void, a4: ptr void, a5: ptr void, a6: ptr void) -> void { unsafe {
    var ps: [6]ptr void = [a1, a2, a3, a4, a5, a6];
    var i: i32 = 0;
    var s: ptr const c_char = raw_ptr(format) as ptr const c_char;
    while (*s != 0) {
        if (match_str((&s) as ptr (ptr const c_char), "%7s") != 0) {
            var t7: S7 = *(ps[i] as ptr S7);
            var r1: c_int = printf("%.7s", raw_ptr(t7.x) as ptr const c_char);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%9s") != 0) {
            var t9: S9 = *(ps[i] as ptr S9);
            var r2: c_int = printf("%.9s", raw_ptr(t9.x) as ptr const c_char);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa11") != 0) {
            var x: Hfa11 = *(ps[i] as ptr Hfa11);
            var r11: c_int = printf("%.1f", x.a);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa12") != 0) {
            var x: Hfa12 = *(ps[i] as ptr Hfa12);
            var r12: c_int = printf("%.1f,%.1f", x.a, x.a);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa13") != 0) {
            var x: Hfa13 = *(ps[i] as ptr Hfa13);
            var r13: c_int = printf("%.1f,%.1f", x.a, x.c);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa14") != 0) {
            var x: Hfa14 = *(ps[i] as ptr Hfa14);
            var r14: c_int = printf("%.1f,%.1f", x.a, x.d);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa21") != 0) {
            var x: Hfa21 = *(ps[i] as ptr Hfa21);
            var r21: c_int = printf("%.1f", x.a);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa22") != 0) {
            var x: Hfa22 = *(ps[i] as ptr Hfa22);
            var r22: c_int = printf("%.1f,%.1f", x.a, x.a);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa23") != 0) {
            var x: Hfa23 = *(ps[i] as ptr Hfa23);
            var r23: c_int = printf("%.1f,%.1f", x.a, x.c);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa24") != 0) {
            var x: Hfa24 = *(ps[i] as ptr Hfa24);
            var r24: c_int = printf("%.1f,%.1f", x.a, x.d);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa31") != 0) {
            var x: Hfa31 = *(ps[i] as ptr Hfa31);
            var r31: c_int = printf("%.1Lf", x.a);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa32") != 0) {
            var x: Hfa32 = *(ps[i] as ptr Hfa32);
            var r32: c_int = printf("%.1Lf,%.1Lf", x.a, x.a);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa33") != 0) {
            var x: Hfa33 = *(ps[i] as ptr Hfa33);
            var r33: c_int = printf("%.1Lf,%.1Lf", x.a, x.c);
            i += 1;
        } else if (match_str((&s) as ptr (ptr const c_char), "%hfa34") != 0) {
            var x: Hfa34 = *(ps[i] as ptr Hfa34);
            var r34: c_int = printf("%.1Lf,%.1Lf", x.a, x.d);
            i += 1;
        } else {
            var r9: c_int = putchar((*s) as c_int);
        }
        s = s + 1;
    }
    var r10: c_int = putchar(10);
} }
fn stdarg() -> void { unsafe {
    var dn: ptr void = null;
    var r: c_int = printf("stdarg:\n");
    myprintf("%9s %9s %9s %9s %9s %9s", (&s9) as ptr void, (&s9) as ptr void, (&s9) as ptr void, (&s9) as ptr void, (&s9) as ptr void, (&s9) as ptr void);
    myprintf("%7s %9s %9s %9s %9s %9s", (&s7) as ptr void, (&s9) as ptr void, (&s9) as ptr void, (&s9) as ptr void, (&s9) as ptr void, (&s9) as ptr void);
    myprintf("HFA long double:", dn, dn, dn, dn, dn, dn);
    myprintf("%hfa34 %hfa34 %hfa34 %hfa34", (&hfa34) as ptr void, (&hfa34) as ptr void, (&hfa34) as ptr void, (&hfa34) as ptr void, dn, dn);
    myprintf("%hfa33 %hfa34 %hfa34 %hfa34", (&hfa33) as ptr void, (&hfa34) as ptr void, (&hfa34) as ptr void, (&hfa34) as ptr void, dn, dn);
    myprintf("%hfa32 %hfa34 %hfa34 %hfa34", (&hfa32) as ptr void, (&hfa34) as ptr void, (&hfa34) as ptr void, (&hfa34) as ptr void, dn, dn);
    myprintf("%hfa31 %hfa34 %hfa34 %hfa34", (&hfa31) as ptr void, (&hfa34) as ptr void, (&hfa34) as ptr void, (&hfa34) as ptr void, dn, dn);
    myprintf("%hfa32 %hfa33 %hfa33 %hfa33 %hfa33", (&hfa32) as ptr void, (&hfa33) as ptr void, (&hfa33) as ptr void, (&hfa33) as ptr void, (&hfa33) as ptr void, dn);
    myprintf("%hfa31 %hfa33 %hfa33 %hfa33 %hfa33", (&hfa31) as ptr void, (&hfa33) as ptr void, (&hfa33) as ptr void, (&hfa33) as ptr void, (&hfa33) as ptr void, dn);
    myprintf("%hfa33 %hfa33 %hfa33 %hfa33", (&hfa33) as ptr void, (&hfa33) as ptr void, (&hfa33) as ptr void, (&hfa33) as ptr void, dn, dn);
    myprintf("%hfa34 %hfa32 %hfa32 %hfa32 %hfa32", (&hfa34) as ptr void, (&hfa32) as ptr void, (&hfa32) as ptr void, (&hfa32) as ptr void, (&hfa32) as ptr void, dn);
    myprintf("%hfa33 %hfa32 %hfa32 %hfa32 %hfa32", (&hfa33) as ptr void, (&hfa32) as ptr void, (&hfa32) as ptr void, (&hfa32) as ptr void, (&hfa32) as ptr void, dn);
    myprintf("%hfa34 %hfa32 %hfa31 %hfa31 %hfa31 %hfa31", (&hfa34) as ptr void, (&hfa32) as ptr void, (&hfa31) as ptr void, (&hfa31) as ptr void, (&hfa31) as ptr void, (&hfa31) as ptr void);
    myprintf("HFA double:", dn, dn, dn, dn, dn, dn);
    myprintf("%hfa24 %hfa24 %hfa24 %hfa24", (&hfa24) as ptr void, (&hfa24) as ptr void, (&hfa24) as ptr void, (&hfa24) as ptr void, dn, dn);
    myprintf("%hfa23 %hfa24 %hfa24 %hfa24", (&hfa23) as ptr void, (&hfa24) as ptr void, (&hfa24) as ptr void, (&hfa24) as ptr void, dn, dn);
    myprintf("%hfa22 %hfa24 %hfa24 %hfa24", (&hfa22) as ptr void, (&hfa24) as ptr void, (&hfa24) as ptr void, (&hfa24) as ptr void, dn, dn);
    myprintf("%hfa21 %hfa24 %hfa24 %hfa24", (&hfa21) as ptr void, (&hfa24) as ptr void, (&hfa24) as ptr void, (&hfa24) as ptr void, dn, dn);
    myprintf("%hfa22 %hfa23 %hfa23 %hfa23 %hfa23", (&hfa22) as ptr void, (&hfa23) as ptr void, (&hfa23) as ptr void, (&hfa23) as ptr void, (&hfa23) as ptr void, dn);
    myprintf("%hfa21 %hfa23 %hfa23 %hfa23 %hfa23", (&hfa21) as ptr void, (&hfa23) as ptr void, (&hfa23) as ptr void, (&hfa23) as ptr void, (&hfa23) as ptr void, dn);
    myprintf("%hfa23 %hfa23 %hfa23 %hfa23", (&hfa23) as ptr void, (&hfa23) as ptr void, (&hfa23) as ptr void, (&hfa23) as ptr void, dn, dn);
    myprintf("%hfa24 %hfa22 %hfa22 %hfa22 %hfa22", (&hfa24) as ptr void, (&hfa22) as ptr void, (&hfa22) as ptr void, (&hfa22) as ptr void, (&hfa22) as ptr void, dn);
    myprintf("%hfa23 %hfa22 %hfa22 %hfa22 %hfa22", (&hfa23) as ptr void, (&hfa22) as ptr void, (&hfa22) as ptr void, (&hfa22) as ptr void, (&hfa22) as ptr void, dn);
    myprintf("%hfa24 %hfa22 %hfa21 %hfa21 %hfa21 %hfa21", (&hfa24) as ptr void, (&hfa22) as ptr void, (&hfa21) as ptr void, (&hfa21) as ptr void, (&hfa21) as ptr void, (&hfa21) as ptr void);
    myprintf("HFA float:", dn, dn, dn, dn, dn, dn);
    myprintf("%hfa14 %hfa14 %hfa14 %hfa14", (&hfa14) as ptr void, (&hfa14) as ptr void, (&hfa14) as ptr void, (&hfa14) as ptr void, dn, dn);
    myprintf("%hfa13 %hfa14 %hfa14 %hfa14", (&hfa13) as ptr void, (&hfa14) as ptr void, (&hfa14) as ptr void, (&hfa14) as ptr void, dn, dn);
    myprintf("%hfa12 %hfa14 %hfa14 %hfa14", (&hfa12) as ptr void, (&hfa14) as ptr void, (&hfa14) as ptr void, (&hfa14) as ptr void, dn, dn);
    myprintf("%hfa11 %hfa14 %hfa14 %hfa14", (&hfa11) as ptr void, (&hfa14) as ptr void, (&hfa14) as ptr void, (&hfa14) as ptr void, dn, dn);
    myprintf("%hfa12 %hfa13 %hfa13 %hfa13 %hfa13", (&hfa12) as ptr void, (&hfa13) as ptr void, (&hfa13) as ptr void, (&hfa13) as ptr void, (&hfa13) as ptr void, dn);
    myprintf("%hfa11 %hfa13 %hfa13 %hfa13 %hfa13", (&hfa11) as ptr void, (&hfa13) as ptr void, (&hfa13) as ptr void, (&hfa13) as ptr void, (&hfa13) as ptr void, dn);
    myprintf("%hfa13 %hfa13 %hfa13 %hfa13", (&hfa13) as ptr void, (&hfa13) as ptr void, (&hfa13) as ptr void, (&hfa13) as ptr void, dn, dn);
    myprintf("%hfa14 %hfa12 %hfa12 %hfa12 %hfa12", (&hfa14) as ptr void, (&hfa12) as ptr void, (&hfa12) as ptr void, (&hfa12) as ptr void, (&hfa12) as ptr void, dn);
    myprintf("%hfa13 %hfa12 %hfa12 %hfa12 %hfa12", (&hfa13) as ptr void, (&hfa12) as ptr void, (&hfa12) as ptr void, (&hfa12) as ptr void, (&hfa12) as ptr void, dn);
    myprintf("%hfa14 %hfa12 %hfa11 %hfa11 %hfa11 %hfa11", (&hfa14) as ptr void, (&hfa12) as ptr void, (&hfa11) as ptr void, (&hfa11) as ptr void, (&hfa11) as ptr void, (&hfa11) as ptr void);
} }
fn pll(x: c_ulonglong) -> void { unsafe {
    var r: c_int = printf("%llx\n", x);
} }
fn movi() -> void { unsafe {
    var r: c_int = printf("MOVI:\n");
    pll(0);
    pll(0xabcd);
    pll(0xabcd0000);
    pll(0xabcd00000000);
    pll(0xabcd000000000000);
    pll(0xffffabcd);
    pll(0xabcdffff);
    pll(0xffffffffffffabcd);
    pll(0xffffffffabcdffff);
    pll(0xffffabcdffffffff);
    pll(0xabcdffffffffffff);
    pll(0xaaaaaaaa);
    pll(0x5555555555555555);
    pll(0x77777777);
    pll(0x3333333333333333);
    pll(0xf8f8f8f8);
    pll(0x1e1e1e1e1e1e1e1e);
    pll(0x3f803f80);
    pll(0x01ff01ff01ff01ff);
    pll(0x007fffc0);
    pll(0x03fff80003fff800);
    pll(0x0007fffffffffe00);
    pll(0xabcd1234);
    pll(0xabcd00001234);
    pll(0xabcd000000001234);
    pll(0xabcd12340000);
    pll(0xabcd000012340000);
    pll(0xabcd123400000000);
    pll(0xffffffffabcd1234);
    pll(0xffffabcdffff1234);
    pll(0xabcdffffffff1234);
    pll(0xffffabcd1234ffff);
    pll(0xabcdffff1234ffff);
    pll(0xabcd1234ffffffff);
    pll(0xffffef0123456789);
    pll(0xabcdef012345ffff);
    pll(0xabcdef0123456789);
} }
fn addip0(x: u32) -> u32 {
    return x + 0;
}
fn sublp0(x: u64) -> u64 {
    return x - 0;
}
fn addip123(x: u32) -> u32 {
    return x + 123;
}
fn addlm123(x: u64) -> u64 {
    return x + (0 - 123);
}
fn sublp4095(x: u64) -> u64 {
    return x - 4095;
}
fn subim503808(x: u32) -> u32 {
    return x - (0 - 503808);
}
fn addp12345(x: u64) -> u64 {
    return x + 12345;
}
fn subp12345(x: u32) -> u32 {
    return x - 12345;
}
fn mvni(x: u32) -> u32 {
    return 0xffffffff - x;
}
fn negl(x: u64) -> u64 {
    return 0 - x;
}
fn rsbi123(x: u32) -> u32 {
    return 123 - x;
}
fn rsbl123(x: u64) -> u64 {
    return 123 - x;
}
fn andi0(x: u32) -> u32 {
    return x & 0;
}
fn andlm1(x: u64) -> u64 {
    return x & (0 - 1);
}
fn orrl0(x: u64) -> u64 {
    return x | 0;
}
fn orrim1(x: u32) -> u32 {
    return x | (0 - 1);
}
fn eori0(x: u32) -> u32 {
    return x ^ 0;
}
fn eorlm1(x: u64) -> u64 {
    return x ^ (0 - 1);
}
fn and0xf0(x: u32) -> u32 {
    return x & 0xf0;
}
fn orr0xf0(x: u64) -> u64 {
    return x | 0xf0;
}
fn eor0xf0(x: u64) -> u64 {
    return x ^ 0xf0;
}
fn lsli0(x: u32) -> u32 {
    return x << 0;
}
fn lsri0(x: u32) -> u32 {
    return x >> 0;
}
fn asrl0(x: i64) -> i64 {
    return x >> 0;
}
fn lsli1(x: u32) -> u32 {
    return x << 1;
}
fn lsli31(x: u32) -> u32 {
    return x << 31;
}
fn lsll1(x: u64) -> u64 {
    return x << 1;
}
fn lsll63(x: u64) -> u64 {
    return x << 63;
}
fn lsri1(x: u32) -> u32 {
    return x >> 1;
}
fn lsri31(x: u32) -> u32 {
    return x >> 31;
}
fn lsrl1(x: u64) -> u64 {
    return x >> 1;
}
fn lsrl63(x: u64) -> u64 {
    return x >> 63;
}
fn asri1(x: i32) -> i32 {
    return x >> 1;
}
fn asri31(x: i32) -> i32 {
    return x >> 31;
}
fn asrl1(x: i64) -> i64 {
    return x >> 1;
}
fn asrl63(x: i64) -> i64 {
    return x >> 63;
}
fn opi() -> void {
    var x: i32 = 1000;
    pll(addip0(x as u32) as c_ulonglong);
    pll(sublp0(x as u64) as c_ulonglong);
    pll(addip123(x as u32) as c_ulonglong);
    pll(addlm123(x as u64) as c_ulonglong);
    pll(sublp4095(x as u64) as c_ulonglong);
    pll(subim503808(x as u32) as c_ulonglong);
    pll(addp12345(x as u64) as c_ulonglong);
    pll(subp12345(x as u32) as c_ulonglong);
    pll(mvni(x as u32) as c_ulonglong);
    pll(negl(x as u64) as c_ulonglong);
    pll(rsbi123(x as u32) as c_ulonglong);
    pll(rsbl123(x as u64) as c_ulonglong);
    pll(andi0(x as u32) as c_ulonglong);
    pll(andlm1(x as u64) as c_ulonglong);
    pll(orrl0(x as u64) as c_ulonglong);
    pll(orrim1(x as u32) as c_ulonglong);
    pll(eori0(x as u32) as c_ulonglong);
    pll(eorlm1(x as u64) as c_ulonglong);
    pll(and0xf0(x as u32) as c_ulonglong);
    pll(orr0xf0(x as u64) as c_ulonglong);
    pll(eor0xf0(x as u64) as c_ulonglong);
    pll(lsli0(x as u32) as c_ulonglong);
    pll(lsri0(x as u32) as c_ulonglong);
    pll(asrl0(x as i64) as c_ulonglong);
    pll(lsli1(x as u32) as c_ulonglong);
    pll(lsli31(x as u32) as c_ulonglong);
    pll(lsll1(x as u64) as c_ulonglong);
    pll(lsll63(x as u64) as c_ulonglong);
    pll(lsri1(x as u32) as c_ulonglong);
    pll(lsri31(x as u32) as c_ulonglong);
    pll(lsrl1(x as u64) as c_ulonglong);
    pll(lsrl63(x as u64) as c_ulonglong);
    pll(asri1(x as i32) as c_ulonglong);
    pll(asri31(x as i32) as c_ulonglong);
    pll(asrl1(x as i64) as c_ulonglong);
    pll(asrl63(x as i64) as c_ulonglong);
}
fn pcs() -> void {
    arg();
    ret();
    stdarg();
    movi();
    opi();
}
fn main() -> i32 {
    pcs();
    return 0;
}
