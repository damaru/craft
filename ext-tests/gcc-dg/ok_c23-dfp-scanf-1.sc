// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c23-dfp-scanf-1.c
// tags: portable needs-libc c99
// c-note: dg-do compile, -std=c23 -pedantic -Wformat acceptance of the
// decimal-float scanf conversions (%Ha..%HG, %Da..%DG, %DDa..%DDG) with
// dg-require-effective-target dfp. SafeC has no _Decimal32/64/128 type, so
// as in ok_c23-dfp-printf-1.sc the three parameters become ptr f64
// placeholders; scanf is declared extern "C" and the format strings are
// passed verbatim via bound str vars and raw_ptr. The checker does not
// validate variadic arguments against the format, so the calls type-check
// as written. main is added (the C file is compile-only with no main).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
    var fmt_0: str = "%Ha";
    var fmt_1: str = "%HA";
    var fmt_2: str = "%He";
    var fmt_3: str = "%HE";
    var fmt_4: str = "%Hf";
    var fmt_5: str = "%HF";
    var fmt_6: str = "%Hg";
    var fmt_7: str = "%HG";
    var fmt_8: str = "%Da";
    var fmt_9: str = "%DA";
    var fmt_10: str = "%De";
    var fmt_11: str = "%DE";
    var fmt_12: str = "%Df";
    var fmt_13: str = "%DF";
    var fmt_14: str = "%Dg";
    var fmt_15: str = "%DG";
    var fmt_16: str = "%DDa";
    var fmt_17: str = "%DDA";
    var fmt_18: str = "%DDe";
    var fmt_19: str = "%DDE";
    var fmt_20: str = "%DDf";
    var fmt_21: str = "%DDF";
    var fmt_22: str = "%DDg";
    var fmt_23: str = "%DDG";
fn foo(d32: ptr f64, d64: ptr f64, d128: ptr f64) -> void {
    var r0: c_int = scanf(raw_ptr(fmt_0) as ptr const c_char, d32);
    var r1: c_int = scanf(raw_ptr(fmt_1) as ptr const c_char, d32);
    var r2: c_int = scanf(raw_ptr(fmt_2) as ptr const c_char, d32);
    var r3: c_int = scanf(raw_ptr(fmt_3) as ptr const c_char, d32);
    var r4: c_int = scanf(raw_ptr(fmt_4) as ptr const c_char, d32);
    var r5: c_int = scanf(raw_ptr(fmt_5) as ptr const c_char, d32);
    var r6: c_int = scanf(raw_ptr(fmt_6) as ptr const c_char, d32);
    var r7: c_int = scanf(raw_ptr(fmt_7) as ptr const c_char, d32);
    var r8: c_int = scanf(raw_ptr(fmt_8) as ptr const c_char, d64);
    var r9: c_int = scanf(raw_ptr(fmt_9) as ptr const c_char, d64);
    var r10: c_int = scanf(raw_ptr(fmt_10) as ptr const c_char, d64);
    var r11: c_int = scanf(raw_ptr(fmt_11) as ptr const c_char, d64);
    var r12: c_int = scanf(raw_ptr(fmt_12) as ptr const c_char, d64);
    var r13: c_int = scanf(raw_ptr(fmt_13) as ptr const c_char, d64);
    var r14: c_int = scanf(raw_ptr(fmt_14) as ptr const c_char, d64);
    var r15: c_int = scanf(raw_ptr(fmt_15) as ptr const c_char, d64);
    var r16: c_int = scanf(raw_ptr(fmt_16) as ptr const c_char, d128);
    var r17: c_int = scanf(raw_ptr(fmt_17) as ptr const c_char, d128);
    var r18: c_int = scanf(raw_ptr(fmt_18) as ptr const c_char, d128);
    var r19: c_int = scanf(raw_ptr(fmt_19) as ptr const c_char, d128);
    var r20: c_int = scanf(raw_ptr(fmt_20) as ptr const c_char, d128);
    var r21: c_int = scanf(raw_ptr(fmt_21) as ptr const c_char, d128);
    var r22: c_int = scanf(raw_ptr(fmt_22) as ptr const c_char, d128);
    var r23: c_int = scanf(raw_ptr(fmt_23) as ptr const c_char, d128);
    return;
}
fn main() -> i32 {
    return 0;
}
