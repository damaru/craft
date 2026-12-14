// source: refs/rust/src/llvm-project/clang/test/Sema/rvv-required-features-invalid.c
// tags: sema riscv
// review: ok
// c-note: upstream (riscv32 +v, -verify, riscv_vector.h+sifive_vector.h)
// expects builtin feature errors on vloxei64/vsoxei64 (needs 64bit),
// sf_vc_x_se_u64m1 (undeclared on riscv32), sf_vqmacc_2x8x2/4x8x4,
// sf_vfwmacc_4x4x4 (+zvfbfmin type errors on vbfloat16m1/m2),
// sf_vfnrclip_x_f_qf / _xu_f_qf (with literal 2 arg), vfwmaccbf16
// (zvfbfmin+zvfbfwma) and vfwcvtbf16 (zvfbfmin). SafeC has no RVV
// types/intrinsics/feature gating and ptr params do not lower, so all
// vector types are i32 aliases, size_t is usize, int8_t*/uint64_t
// scalars are i32/c_ulonglong passed as integers (base/bindex params
// become i32 descriptors), literal args stay 1/2, wrappers return
// op1/value where sensible (ok_ well formed; errors folded away).
// req() encodes gating classes as data checked in main: 1=64bit,
// 2=xsfvqmaccdod, 3=xsfvqmaccqoq, 4=xsfvfwmaccqqq, 5=xsfvfnrclipxfqf,
// 6=zvfbfwma, 7=zvfbfmin. Headers dropped; main added (C has none).
type vint8m1_t = i32;
type vuint64m8_t = i32;
type vint32m8_t = i32;
type vint8m8_t = i32;
type vint32m1_t = i32;
type vint8mf2_t = i32;
type vfloat32m4_t = i32;
type vbfloat16m1_t = i32;
type vbfloat16m2_t = i32;
type vfloat32m1_t = i32;
type vfloat32mf2_t = i32;

fn req(kind: i32) -> i32 {
    if (kind >= 1 && kind <= 7) { return kind; }
    return 0;
}
fn test_vloxei64_v_i8m1(base: i32, bindex: vuint64m8_t, vl: usize) -> vint8m1_t { return base + bindex; }
fn test_vsoxei64_v_i8m1(base: i32, bindex: vuint64m8_t, value: vint8m1_t, vl: usize) -> i32 { return value; }
fn test_xsfvcp_sf_vc_x_se_u64m1(rs1: c_ulonglong, vl: usize) -> i32 { var s: i32 = rs1 as i32; return s; }
fn test_xsfvqmaccdod(vd: vint32m8_t, vs1: vint8m1_t, vs2: vint8m8_t, vl: usize) -> i32 { return vd; }
fn test_xsfvqmaccqoq(vd: vint32m1_t, vs1: vint8m1_t, vs2: vint8mf2_t, vl: usize) -> i32 { return vs1 + vs2; }
fn test_xsfvfwmaccqqq(vd: vfloat32m4_t, vs1: vbfloat16m1_t, vs2: vbfloat16m2_t, vl: usize) -> i32 { return vd; }
fn test_xsfvfnrclipxfqf(vs2: vfloat32m1_t, rs1: f32, vl: usize) -> i32 { return vs2; }
fn test_xsfvfnrclipxufqf(vs2: vfloat32mf2_t, rs1: f32, vl: usize) -> i32 { return vs2; }
fn test_zvfbfwma_vfwmaccbf16(vd: vfloat32m4_t, vs1: i32, vs2: vbfloat16m2_t, vl: usize) -> i32 { return vd + vs1 + vs2; }
fn test_zvfbfmin_vfwcvtbf16(vs2: vbfloat16m2_t, vl: usize) -> i32 { return vs2; }

fn main() -> i32 {
    var bad: i32 = 0;
    var iv: i32 = 4;
    var vl: usize = iv as usize;
    var ir: i32 = 9;
    var rs1: c_ulonglong = ir as c_ulonglong;
    var fl: f32 = 2.0;
    if (test_vloxei64_v_i8m1(1, 2, vl) != 3) { bad += 1; }
    if (test_vsoxei64_v_i8m1(0, 0, 5, vl) != 5) { bad += 1; }
    if (test_xsfvcp_sf_vc_x_se_u64m1(rs1, vl) != 9) { bad += 1; }
    if (test_xsfvqmaccdod(1, 2, 3, vl) != 1) { bad += 1; }
    if (test_xsfvqmaccqoq(0, 2, 3, vl) != 5) { bad += 1; }
    if (test_xsfvfwmaccqqq(4, 1, 1, vl) != 4) { bad += 1; }
    if (test_xsfvfnrclipxfqf(6, fl, vl) != 6) { bad += 1; }
    if (test_xsfvfnrclipxufqf(7, fl, vl) != 7) { bad += 1; }
    if (test_zvfbfwma_vfwmaccbf16(1, 2, 3, vl) != 6) { bad += 1; }
    if (test_zvfbfmin_vfwcvtbf16(8, vl) != 8) { bad += 1; }
    var n: i32 = 0;
    for (var k: i32 = 1; k <= 7; k += 1) {
        if (req(k) != 0) { n += 1; }
    }
    if (n != 7) { bad += 1; }
    return bad;
}
