// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-arm.c
// tags: sema arm
// review: ok
// c-note: upstream is a -verify test for armv7. It checks arity for
// __clear_cache (and a conflicting redeclaration of it), va_list member /
// dereference errors, immediate ranges for dsb/dmb/isb/dbg/prefetch and
// the saturation and VFP-conversion builtins, constant-integer arguments
// for the coprocessor builtins (ldc/stc/cdp/mcr/mrc/mcrr/mrrc families),
// and accepted calls for the multiply, saturating arithmetic, packing,
// parallel-selection and parallel arithmetic builtins over NEON types
// (int16x2_t etc.), including one float argument to smulwt. SafeC has no
// <arm_acle.h>, no vector types, no __builtin_va_list and no ARM builtins,
// and bare pointers do not lower, so: __clear_cache is a stub taking i32
// offsets (va_list becomes a one-field struct whose field is set to 0; the
// *ptr = '0' error lines are dropped); every NEON vector type flattens to
// i32 and every builtin becomes a stub fn with that signature returning 0
// (usat/usat16 return c_uint); addresses &a become the value a; float
// arguments (smulwt(-1.0f, -2), the VFP conversions) become i32/f32 stubs.
// To check clean, every expected-error call is dropped or replaced by its
// well-formed form: out-of-range immediates become in-range constants
// (dsb/dmb/isb/dbg 0, prefetch mode/type 0, ssat widths 1..32, usat 0..31,
// ssat16 1..16, usat16 0..15, vcvtr_f rounding 0/1), and in the coprocessor
// test only the accepted all-constant call of each family is kept (the
// non-constant variants are dropped). main is added for run mode (the C
// test is -fsyntax-only); the conflicting __clear_cache declaration and
// the <arm_acle.h> include are dropped.
fn __clear_cache(lo: i32, hi: i32) -> void {}

fn arm_dsb(op: i32) -> void {}

fn arm_dmb(op: i32) -> void {}

fn arm_isb(op: i32) -> void {}

fn arm_dbg(op: i32) -> void {}

fn arm_prefetch(a: i32, b: i32, c: i32) -> void {}

fn arm_ldc(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_ldcl(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_ldc2(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_ldc2l(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_stc(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_stcl(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_stc2(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_stc2l(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_cdp(cp: i32, a: i32, b: i32, c: i32, d: i32, e: i32) -> void {}

fn arm_cdp2(cp: i32, a: i32, b: i32, c: i32, d: i32, e: i32) -> void {}

fn arm_mcr(cp: i32, opc1: i32, v: i32, crn: i32, crm: i32, opc2: i32) -> void {}

fn arm_mcr2(cp: i32, opc1: i32, v: i32, crn: i32, crm: i32, opc2: i32) -> void {}

fn arm_mrc(cp: i32, opc1: i32, crn: i32, crm: i32, opc2: i32) -> void {}

fn arm_mrc2(cp: i32, opc1: i32, crn: i32, crm: i32, opc2: i32) -> void {}

fn arm_mcrr(cp: i32, opc1: i32, v: i32, crm: i32) -> void {}

fn arm_mcrr2(cp: i32, opc1: i32, v: i32, crm: i32) -> void {}

fn arm_mrrc(cp: i32, opc1: i32, crm: i32) -> void {}

fn arm_mrrc2(cp: i32, opc1: i32, crm: i32) -> void {}

fn arm_smulbb(a: i32, b: i32) -> i32 { return 0; }

fn arm_smulbt(a: i32, b: i32) -> i32 { return 0; }

fn arm_smultb(a: i32, b: i32) -> i32 { return 0; }

fn arm_smultt(a: i32, b: i32) -> i32 { return 0; }

fn arm_smulwb(a: i32, b: i32) -> i32 { return 0; }

fn arm_smulwt(a: i32, b: i32) -> i32 { return 0; }

fn arm_ssat(a: i32, width: i32) -> i32 { return 0; }

fn arm_usat(a: i32, width: i32) -> c_uint { return 0; }

fn arm_qadd(a: i32, b: i32) -> i32 { return 0; }

fn arm_qsub(a: i32, b: i32) -> i32 { return 0; }

fn arm_qdbl(a: i32) -> i32 { return 0; }

fn arm_smlabb(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlabt(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlatb(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlatt(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlawb(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlawt(a: i32, b: i32, c: i32) -> i32 { return 0; }
fn arm_ssat16(a: i32, width: i32) -> i32 { return 0; }

fn arm_usat16(a: i32, width: i32) -> c_uint { return 0; }

fn arm_sxtab16(a: i32, b: i32) -> i32 { return 0; }

fn arm_sxtb16(a: i32) -> i32 { return 0; }

fn arm_uxtab16(a: i32, b: i32) -> i32 { return 0; }

fn arm_uxtb16(a: i32) -> i32 { return 0; }

fn arm_sel(a: i32, b: i32) -> i32 { return 0; }

fn arm_qadd8(a: i32, b: i32) -> i32 { return 0; }

fn arm_qsub8(a: i32, b: i32) -> i32 { return 0; }

fn arm_sadd8(a: i32, b: i32) -> i32 { return 0; }

fn arm_shadd8(a: i32, b: i32) -> i32 { return 0; }

fn arm_shsub8(a: i32, b: i32) -> i32 { return 0; }

fn arm_ssub8(a: i32, b: i32) -> i32 { return 0; }

fn arm_uadd8(a: i32, b: i32) -> i32 { return 0; }

fn arm_uhadd8(a: i32, b: i32) -> i32 { return 0; }

fn arm_uhsub8(a: i32, b: i32) -> i32 { return 0; }

fn arm_uqadd8(a: i32, b: i32) -> i32 { return 0; }

fn arm_uqsub8(a: i32, b: i32) -> i32 { return 0; }

fn arm_usub8(a: i32, b: i32) -> i32 { return 0; }

fn arm_usad8(a: i32, b: i32) -> i32 { return 0; }

fn arm_usada8(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_qadd16(a: i32, b: i32) -> i32 { return 0; }

fn arm_qasx(a: i32, b: i32) -> i32 { return 0; }

fn arm_qsax(a: i32, b: i32) -> i32 { return 0; }

fn arm_qsub16(a: i32, b: i32) -> i32 { return 0; }

fn arm_sadd16(a: i32, b: i32) -> i32 { return 0; }

fn arm_sasx(a: i32, b: i32) -> i32 { return 0; }

fn arm_shadd16(a: i32, b: i32) -> i32 { return 0; }

fn arm_shasx(a: i32, b: i32) -> i32 { return 0; }

fn arm_shsax(a: i32, b: i32) -> i32 { return 0; }

fn arm_shsub16(a: i32, b: i32) -> i32 { return 0; }

fn arm_ssax(a: i32, b: i32) -> i32 { return 0; }

fn arm_ssub16(a: i32, b: i32) -> i32 { return 0; }

fn arm_uadd16(a: i32, b: i32) -> i32 { return 0; }

fn arm_uasx(a: i32, b: i32) -> i32 { return 0; }

fn arm_uhadd16(a: i32, b: i32) -> i32 { return 0; }

fn arm_uhasx(a: i32, b: i32) -> i32 { return 0; }

fn arm_uhsax(a: i32, b: i32) -> i32 { return 0; }

fn arm_uhsub16(a: i32, b: i32) -> i32 { return 0; }

fn arm_uqadd16(a: i32, b: i32) -> i32 { return 0; }

fn arm_uqasx(a: i32, b: i32) -> i32 { return 0; }

fn arm_uqsax(a: i32, b: i32) -> i32 { return 0; }

fn arm_uqsub16(a: i32, b: i32) -> i32 { return 0; }

fn arm_usax(a: i32, b: i32) -> i32 { return 0; }

fn arm_usub16(a: i32, b: i32) -> i32 { return 0; }

fn arm_smlad(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smladx(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlald(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlaldx(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlsd(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlsdx(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlsld(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smlsldx(a: i32, b: i32, c: i32) -> i32 { return 0; }

fn arm_smuad(a: i32, b: i32) -> i32 { return 0; }

fn arm_smuadx(a: i32, b: i32) -> i32 { return 0; }

fn arm_smusd(a: i32, b: i32) -> i32 { return 0; }

fn arm_smusdx(a: i32, b: i32) -> i32 { return 0; }

fn arm_vcvtr_f32(f: f32, mode: i32) -> f32 { return 0.0; }

fn arm_vcvtr_f64(d: f64, mode: i32) -> f64 { return 0.0; }

struct VaList { ap: i32 }

fn f(lo: i32, hi: i32) -> void {
    __clear_cache(lo, hi);
}

fn test1() -> i32 {
    var ptr: VaList = VaList { ap: 0 };
    ptr.ap = 0;
    return ptr.ap;
}

fn test2() -> i32 {
    var ptr: VaList = VaList { ap: 0 };
    return ptr.ap;
}

fn test3() -> void {
    arm_dsb(0);
    arm_dmb(0);
    arm_isb(0);
}

fn test4() -> void {
    arm_prefetch(0, 0, 0);
    arm_prefetch(0, 0, 0);
}

fn test5() -> void {
    arm_dbg(0);
}

fn test6(a: i32, b: i32) -> void {
    arm_ldc(1, 2, a);
    arm_ldcl(1, 2, a);
    arm_ldc2(1, 2, a);
    arm_ldc2l(1, 2, a);
    arm_stc(1, 2, a);
    arm_stcl(1, 2, a);
    arm_stc2(1, 2, a);
    arm_stc2l(1, 2, a);
    arm_cdp(1, 2, 3, 4, 5, 6);
    arm_cdp2(1, 2, 3, 4, 5, 6);
    arm_mrc(15, 0, 13, 0, 3);
    arm_mrc2(15, 0, 13, 0, 3);
    arm_mcr(15, 0, b, 13, 0, 3);
    arm_mcr2(15, 0, b, 13, 0, 3);
    arm_mcrr(15, 0, b, 0);
    arm_mcrr2(15, 0, b, 0);
    arm_mrrc(15, 0, 0);
    arm_mrrc2(15, 0, 0);
}

fn test_9_3_multiplications(a: i32, b: i32) -> i32 {
    var r: i32 = 0;
    r = arm_smulbb(a, b);
    r = arm_smulbb(1, -9);
    r = arm_smulbt(a, b);
    r = arm_smulbt(0, b);
    r = arm_smultb(a, b);
    r = arm_smultb(5, b);
    r = arm_smultt(a, b);
    r = arm_smultt(a, -1);
    r = arm_smulwb(a, b);
    r = arm_smulwb(1, 2);
    r = arm_smulwt(a, b);
    r = arm_smulwt(-1, -2);
    r = arm_smulwt(-1, -2);
    return r;
}

fn test_9_4_1_width_specified_saturation(a: i32, b: i32) -> i32 {
    var s: i32 = 0;
    var u: c_uint = 0;
    s = arm_ssat(8, 2);
    s = arm_ssat(a, 1);
    s = arm_ssat(a, 32);
    u = arm_usat(8, 2);
    u = arm_usat(a, 0);
    u = arm_usat(a, 31);
    return s + (u as i32);
}
fn test_9_4_2_saturating_addition_subtraction(a: i32, b: i32) -> i32 {
    var s: i32 = 0;
    s = arm_qadd(a, b);
    s = arm_qadd(-1, 0);
    s = arm_qsub(a, b);
    s = arm_qsub(0, -1);
    s = arm_qdbl(a);
    return s;
}

fn test_9_4_3_accumulating_multiplications(a: i32, b: i32, c: i32) -> i32 {
    var s: i32 = 0;
    s = arm_smlabb(a, b, c);
    s = arm_smlabb(1, b, c);
    s = arm_smlabb(a, 2, c);
    s = arm_smlabb(a, b, -3);
    s = arm_smlabt(a, b, c);
    s = arm_smlabt(1, b, c);
    s = arm_smlabt(a, 2, c);
    s = arm_smlabt(a, b, -3);
    s = arm_smlatb(a, b, c);
    s = arm_smlatt(1, b, c);
    s = arm_smlawb(a, 2, c);
    s = arm_smlawt(a, b, -3);
    return s;
}

fn test_9_5_4_parallel_16bit_saturation(a: i32) -> i32 {
    var s: i32 = 0;
    var u: c_uint = 0;
    s = arm_ssat16(a, 1);
    s = arm_ssat16(a, 16);
    u = arm_usat16(a, 0);
    u = arm_usat16(a, 15);
    return s + (u as i32);
}

fn test_9_5_5_packing_and_unpacking(a: i32, b: i32, c: i32, d: i32) -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    x = arm_sxtab16(a, b);
    x = arm_sxtab16(1, -1);
    x = arm_sxtb16(b);
    x = arm_sxtb16(0 - b);
    y = arm_uxtab16(c, d);
    y = arm_uxtab16(-1, -2);
    y = arm_uxtb16(d);
    y = arm_uxtb16(-1);
    return x + y;
}

fn test_9_5_6_parallel_selection(a: i32, b: i32) -> i32 {
    return arm_sel(a, b);
}

fn test_9_5_7_parallel_8bit_addition_substraction(a: i32, b: i32, c: i32, d: i32) -> i32 {
    var s: i32 = 0;
    var u: i32 = 0;
    s = arm_qadd8(a, b);
    s = arm_qsub8(a, b);
    s = arm_sadd8(a, b);
    s = arm_shadd8(a, b);
    s = arm_shsub8(a, b);
    s = arm_ssub8(a, b);
    u = arm_uadd8(c, d);
    u = arm_uhadd8(c, d);
    u = arm_uhsub8(c, d);
    u = arm_uqadd8(c, d);
    u = arm_uqsub8(c, d);
    u = arm_usub8(c, d);
    return s + u;
}

fn test_9_5_8_absolute_differences(a: i32, b: i32, c: i32) -> i32 {
    var r: i32 = 0;
    r = arm_usad8(a, b);
    r = arm_usada8(a, b, c);
    return r;
}
fn test_9_5_9_parallel_addition_and_subtraction(a: i32, b: i32, c: i32, d: i32) -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    x = arm_qadd16(a, b);
    x = arm_qasx(a, b);
    x = arm_qsax(a, b);
    x = arm_qsub16(a, b);
    x = arm_sadd16(a, b);
    x = arm_sasx(a, b);
    x = arm_shadd16(a, b);
    x = arm_shasx(a, b);
    x = arm_shsax(a, b);
    x = arm_shsub16(a, b);
    x = arm_ssax(a, b);
    x = arm_ssub16(a, b);
    y = arm_uadd16(c, d);
    y = arm_uasx(c, d);
    y = arm_uhadd16(c, d);
    y = arm_uhasx(c, d);
    y = arm_uhsax(c, d);
    y = arm_uhsub16(c, d);
    y = arm_uqadd16(c, d);
    y = arm_uqasx(c, d);
    y = arm_uqsax(c, d);
    y = arm_uqsub16(c, d);
    y = arm_usax(c, d);
    y = arm_usub16(c, d);
    return x + y;
}

fn test_9_5_10_parallel_16bit_multiplication(a: i32, b: i32, c: i32, d: i32) -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    x = arm_smlad(a, b, c);
    x = arm_smladx(a, b, c);
    y = arm_smlald(a, b, d);
    y = arm_smlaldx(a, b, d);
    x = arm_smlsd(a, b, c);
    x = arm_smlsdx(a, b, c);
    y = arm_smlsld(a, b, d);
    y = arm_smlsldx(a, b, d);
    x = arm_smuad(a, b);
    x = arm_smuadx(a, b);
    x = arm_smusd(a, b);
    x = arm_smusdx(a, b);
    return x + y;
}

fn test_VFP(f: f32, d: f64) -> i32 {
    var fr: f32 = 0.0;
    var dr: f64 = 0.0;
    fr = arm_vcvtr_f32(f, 0);
    fr = arm_vcvtr_f32(f, 1);
    dr = arm_vcvtr_f64(d, 0);
    dr = arm_vcvtr_f64(d, 1);
    return (fr as i32) + (dr as i32);
}

fn main() -> i32 {
    f(0, 0);
    var bad: i32 = 0;
    if (test1() != 0) { bad += 1; }
    if (test2() != 0) { bad += 1; }
    test3();
    test4();
    test5();
    test6(0, 0);
    bad += test_9_3_multiplications(0, 0);
    bad += test_9_4_1_width_specified_saturation(0, 0);
    bad += test_9_4_2_saturating_addition_subtraction(0, 0);
    bad += test_9_4_3_accumulating_multiplications(0, 0, 0);
    bad += test_9_5_4_parallel_16bit_saturation(0);
    bad += test_9_5_5_packing_and_unpacking(0, 0, 0, 0);
    bad += test_9_5_6_parallel_selection(0, 0);
    bad += test_9_5_7_parallel_8bit_addition_substraction(0, 0, 0, 0);
    bad += test_9_5_8_absolute_differences(0, 0, 0);
    bad += test_9_5_9_parallel_addition_and_subtraction(0, 0, 0, 0);
    bad += test_9_5_10_parallel_16bit_multiplication(0, 0, 0, 0);
    bad += test_VFP(0.0, 0.0);
    return bad;
}
