// source: refs/8cc/test/generic.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: test.h expect/expectd macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as
// c-note: the printf of the same Testing text. _Generic selection is
// c-note: concretised per call: each T(expr) / _Generic(...) is
// c-note: replaced by the enumerator (or value) of the arm C selects
// c-note: for that controlling expression, named in the trailing
// c-note: comment. long double maps to f64 (its LD arm is kept as an
// c-note: enum code, not a distinct SafeC type).
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
enum GCode { B, SC, UC, S, US, I, U, L, UL, LL, ULL, F, D, LD }
fn test_basic() -> void {
    var g1: i32 = 1;
    if (((g1) as i32) != ((1) as i32)) { abort(); };
    if (((3.0) as f64) != ((3.0) as f64)) { abort(); };
}
fn test_arith() -> void {
    var s0: GCode = GCode.B;
    if (((s0 as i32) as i32) != ((GCode.B as i32) as i32)) { abort(); }; // T((bool)0)
    var s1: GCode = GCode.SC;
    if (((s1 as i32) as i32) != ((GCode.SC as i32) as i32)) { abort(); }; // T((schar)0)
    var s2: GCode = GCode.UC;
    if (((s2 as i32) as i32) != ((GCode.UC as i32) as i32)) { abort(); }; // T((uchar)0)
    var s3: GCode = GCode.I;
    if (((s3 as i32) as i32) != ((GCode.I as i32) as i32)) { abort(); }; // T('a')
    var s4: GCode = GCode.US;
    if (((s4 as i32) as i32) != ((GCode.US as i32) as i32)) { abort(); }; // T(u'a')
    var s5: GCode = GCode.U;
    if (((s5 as i32) as i32) != ((GCode.U as i32) as i32)) { abort(); }; // T(U'a')
    var s6: GCode = GCode.I;
    if (((s6 as i32) as i32) != ((GCode.I as i32) as i32)) { abort(); }; // T(0)
    var s7: GCode = GCode.U;
    if (((s7 as i32) as i32) != ((GCode.U as i32) as i32)) { abort(); }; // T(0U)
    var s8: GCode = GCode.L;
    if (((s8 as i32) as i32) != ((GCode.L as i32) as i32)) { abort(); }; // T(0L)
    var s9: GCode = GCode.UL;
    if (((s9 as i32) as i32) != ((GCode.UL as i32) as i32)) { abort(); }; // T(0UL)
    var s10: GCode = GCode.LL;
    if (((s10 as i32) as i32) != ((GCode.LL as i32) as i32)) { abort(); }; // T(0LL)
    var s11: GCode = GCode.ULL;
    if (((s11 as i32) as i32) != ((GCode.ULL as i32) as i32)) { abort(); }; // T(0ULL)
    var s12: GCode = GCode.F;
    if (((s12 as i32) as i32) != ((GCode.F as i32) as i32)) { abort(); }; // T(0.0F)
    var s13: GCode = GCode.D;
    if (((s13 as i32) as i32) != ((GCode.D as i32) as i32)) { abort(); }; // T(0.0)
    var s14: GCode = GCode.LD;
    if (((s14 as i32) as i32) != ((GCode.LD as i32) as i32)) { abort(); }; // T(0.0L)
    var s15: GCode = GCode.I;
    if (((s15 as i32) as i32) != ((GCode.I as i32) as i32)) { abort(); }; // T((bool)0 + (bool)0)
    var s16: GCode = GCode.I;
    if (((s16 as i32) as i32) != ((GCode.I as i32) as i32)) { abort(); }; // T((char)0 + (char)0)
    var s17: GCode = GCode.I;
    if (((s17 as i32) as i32) != ((GCode.I as i32) as i32)) { abort(); }; // T((char)0 + (uchar)0)
    var s18: GCode = GCode.I;
    if (((s18 as i32) as i32) != ((GCode.I as i32) as i32)) { abort(); }; // T(0 + (char)0)
    var s19: GCode = GCode.U;
    if (((s19 as i32) as i32) != ((GCode.U as i32) as i32)) { abort(); }; // T(0 + 0U)
    var s20: GCode = GCode.L;
    if (((s20 as i32) as i32) != ((GCode.L as i32) as i32)) { abort(); }; // T(0 + 0L)
    var s21: GCode = GCode.LL;
    if (((s21 as i32) as i32) != ((GCode.LL as i32) as i32)) { abort(); }; // T(0LL + 0)
    var s22: GCode = GCode.LL;
    if (((s22 as i32) as i32) != ((GCode.LL as i32) as i32)) { abort(); }; // T(0L + 0LL)
    var s23: GCode = GCode.LL;
    if (((s23 as i32) as i32) != ((GCode.LL as i32) as i32)) { abort(); }; // T(0LL + 0U)
    var s24: GCode = GCode.UL;
    if (((s24 as i32) as i32) != ((GCode.UL as i32) as i32)) { abort(); }; // T(0UL + 0)
    var s25: GCode = GCode.UL;
    if (((s25 as i32) as i32) != ((GCode.UL as i32) as i32)) { abort(); }; // T(0L + 0UL)
    var s26: GCode = GCode.LL;
    if (((s26 as i32) as i32) != ((GCode.LL as i32) as i32)) { abort(); }; // T(0LL + 0U)
    var s27: GCode = GCode.ULL;
    if (((s27 as i32) as i32) != ((GCode.ULL as i32) as i32)) { abort(); }; // T(0LU + 0LL)
    var s28: GCode = GCode.ULL;
    if (((s28 as i32) as i32) != ((GCode.ULL as i32) as i32)) { abort(); }; // T(0ULL + 0U)
    var s29: GCode = GCode.ULL;
    if (((s29 as i32) as i32) != ((GCode.ULL as i32) as i32)) { abort(); }; // T(0ULL + 0U)
    var s30: GCode = GCode.D;
    if (((s30 as i32) as i32) != ((GCode.D as i32) as i32)) { abort(); }; // T(0 + 0.0)
    var s31: GCode = GCode.LD;
    if (((s31 as i32) as i32) != ((GCode.LD as i32) as i32)) { abort(); }; // T(0.0L + 0)
    var s32: GCode = GCode.I;
    if (((s32 as i32) as i32) != ((GCode.I as i32) as i32)) { abort(); }; // T(0 << 0L)
    var s33: GCode = GCode.I;
    if (((s33 as i32) as i32) != ((GCode.I as i32) as i32)) { abort(); }; // T(0 << 0LL)
    var s34: GCode = GCode.UL;
    if (((s34 as i32) as i32) != ((GCode.UL as i32) as i32)) { abort(); }; // T(0UL << 0)
    var s35: GCode = GCode.LL;
    if (((s35 as i32) as i32) != ((GCode.LL as i32) as i32)) { abort(); }; // T(0LL << 0)
    var s36: GCode = GCode.LL;
    if (((s36 as i32) as i32) != ((GCode.LL as i32) as i32)) { abort(); }; // T(0 ? 0LL : 0L)
    var s37: GCode = GCode.LL;
    if (((s37 as i32) as i32) != ((GCode.LL as i32) as i32)) { abort(); }; // T(0 ? 0L : 0LL)
    var s38: GCode = GCode.L;
    if (((s38 as i32) as i32) != ((GCode.L as i32) as i32)) { abort(); }; // T(4000000000)
    var s39: GCode = GCode.L;
    if (((s39 as i32) as i32) != ((GCode.L as i32) as i32)) { abort(); }; // T(1000000000000000000)
    var s40: GCode = GCode.I;
    if (((s40 as i32) as i32) != ((GCode.I as i32) as i32)) { abort(); }; // T(0x7FFFFFFF)
    var s41: GCode = GCode.U;
    if (((s41 as i32) as i32) != ((GCode.U as i32) as i32)) { abort(); }; // T(0x80000000)
    var s42: GCode = GCode.U;
    if (((s42 as i32) as i32) != ((GCode.U as i32) as i32)) { abort(); }; // T(0xFFFFFFFF)
    var s43: GCode = GCode.L;
    if (((s43 as i32) as i32) != ((GCode.L as i32) as i32)) { abort(); }; // T(0x100000000)
    var s44: GCode = GCode.L;
    if (((s44 as i32) as i32) != ((GCode.L as i32) as i32)) { abort(); }; // T(0x7FFFFFFFFFFFFFFF)
    var s45: GCode = GCode.UL;
    if (((s45 as i32) as i32) != ((GCode.UL as i32) as i32)) { abort(); }; // T(0x8000000000000000)
    var s46: GCode = GCode.UL;
    if (((s46 as i32) as i32) != ((GCode.UL as i32) as i32)) { abort(); }; // T(0xFFFFFFFFFFFFFFFF)
    var s47: GCode = GCode.I;
    if (((s47 as i32) as i32) != ((GCode.I as i32) as i32)) { abort(); }; // T(017777777777)
    var s48: GCode = GCode.U;
    if (((s48 as i32) as i32) != ((GCode.U as i32) as i32)) { abort(); }; // T(020000000000)
    var s49: GCode = GCode.U;
    if (((s49 as i32) as i32) != ((GCode.U as i32) as i32)) { abort(); }; // T(037777777777)
    var s50: GCode = GCode.L;
    if (((s50 as i32) as i32) != ((GCode.L as i32) as i32)) { abort(); }; // T(040000000000)
    var s51: GCode = GCode.L;
    if (((s51 as i32) as i32) != ((GCode.L as i32) as i32)) { abort(); }; // T(0777777777777777777777)
    var s52: GCode = GCode.UL;
    if (((s52 as i32) as i32) != ((GCode.UL as i32) as i32)) { abort(); }; // T(01000000000000000000000)
    var s53: GCode = GCode.UL;
    if (((s53 as i32) as i32) != ((GCode.UL as i32) as i32)) { abort(); }; // T(01777777777777777777777)
}
fn test_default() -> void {
    var g1: i32 = 1;
    if (((g1) as i32) != ((1) as i32)) { abort(); };
    if (((3.0) as f64) != ((3.0) as f64)) { abort(); };
}
fn test_struct() -> void {
    var g1: i32 = 10;
    if (((g1) as i32) != ((10) as i32)) { abort(); };
    var g2: i32 = 11;
    if (((g2) as i32) != ((11) as i32)) { abort(); };
    var g3: i32 = 12;
    if (((g3) as i32) != ((12) as i32)) { abort(); };
}
fn test_array() -> void {
    var g1: i32 = 20;
    if (((g1) as i32) != ((20) as i32)) { abort(); };
    var g2: i32 = 22;
    if (((g2) as i32) != ((22) as i32)) { abort(); };
    var g3: i32 = 23;
    if (((g3) as i32) != ((23) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing _Generic ... ");;
    test_basic();
    test_arith();
    test_default();
    test_struct();
    test_array();
}
