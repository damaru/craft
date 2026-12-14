// source: refs/rust/src/llvm-project/clang/test/Sema/arm-cde-immediates.c
// tags: sema arm
// review: ok
// c-note: upstream checks the immediate-operand ranges and constant-integer
// requirements of the ARM CDE coprocessor builtins (__builtin_arm_cdp/mcr/mrc/
// ldc/stc families and the __arm_cx*/__arm_vcx* immediate forms); almost every
// call is an expected error, plus two groups of coprocessor-configuration
// errors. SafeC has no <arm_cde.h>, no <arm_acle.h>, no vector types and none of
// these builtins, so each builtin becomes a void stub with the same operand
// list, vector operands (uint8x16_t, float16x8_t, int64x2_t) and pointers
// become i32/c_uint, and the addresses `&a` become the value `a` (the pointer is
// not the point). To keep the file checking clean while preserving each group's
// shape, every originally out-of-range or non-constant immediate is replaced by
// the in-range constant 0, and the non-constant operand positions keep the
// variable that upstream allowed there. main is added for the run-mode area.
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

fn arm_ldc(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_ldcl(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_ldc2(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_ldc2l(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_stc(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_stcl(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_stc2(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_stc2l(cp: i32, crd: i32, addr: i32) -> void {}

fn arm_cx1(cp: i32, imm: i32) -> void {}

fn arm_cx1a(cp: i32, val: c_uint, imm: i32) -> void {}

fn arm_cx1d(cp: i32, imm: i32) -> void {}

fn arm_cx1da(cp: i32, val: c_ulonglong, imm: i32) -> void {}

fn arm_cx2(cp: i32, n: c_uint, imm: i32) -> void {}

fn arm_cx2a(cp: i32, val: c_uint, n: c_uint, imm: i32) -> void {}

fn arm_cx2d(cp: i32, n: c_uint, imm: i32) -> void {}

fn arm_cx2da(cp: i32, val: c_ulonglong, n: c_uint, imm: i32) -> void {}

fn arm_cx3(cp: i32, n: c_uint, m: c_uint, imm: i32) -> void {}

fn arm_cx3a(cp: i32, val: c_uint, n: c_uint, m: c_uint, imm: i32) -> void {}

fn arm_cx3d(cp: i32, n: c_uint, m: c_uint, imm: i32) -> void {}

fn arm_cx3da(cp: i32, val: c_ulonglong, n: c_uint, m: c_uint, imm: i32) -> void {}

fn arm_vcx1_u32(cp: i32, imm: i32) -> void {}

fn arm_vcx1a_u32(cp: i32, val: c_uint, imm: i32) -> void {}

fn arm_vcx2_u32(cp: i32, n: c_uint, imm: i32) -> void {}

fn arm_vcx2a_u32(cp: i32, val: c_uint, n: c_uint, imm: i32) -> void {}

fn arm_vcx3_u32(cp: i32, n: c_uint, m: c_uint, imm: i32) -> void {}

fn arm_vcx3a_u32(cp: i32, val: c_uint, n: c_uint, m: c_uint, imm: i32) -> void {}

fn arm_vcx1d_u64(cp: i32, imm: i32) -> void {}

fn arm_vcx1da_u64(cp: i32, val: c_ulonglong, imm: i32) -> void {}

fn arm_vcx2d_u64(cp: i32, n: c_ulonglong, imm: i32) -> void {}

fn arm_vcx2da_u64(cp: i32, val: c_ulonglong, n: c_ulonglong, imm: i32) -> void {}

fn arm_vcx3d_u64(cp: i32, n: c_ulonglong, m: c_ulonglong, imm: i32) -> void {}

fn arm_vcx3da_u64(cp: i32, val: c_ulonglong, n: c_ulonglong, m: c_ulonglong, imm: i32) -> void {}

fn arm_vcx1q_u8(cp: i32, imm: i32) -> void {}

fn arm_vcx1qa(cp: i32, acc: c_uint, imm: i32) -> void {}

fn arm_vcx2q_u8(cp: i32, n: c_uint, imm: i32) -> void {}

fn arm_vcx2q(cp: i32, n: c_uint, imm: i32) -> void {}

fn arm_vcx2qa(cp: i32, n: c_uint, acc: c_uint, imm: i32) -> void {}

fn arm_vcx3q_u8(cp: i32, n: c_uint, m: c_uint, imm: i32) -> void {}

fn arm_vcx3q(cp: i32, n: c_uint, m: c_uint, imm: i32) -> void {}

fn arm_vcx3qa(cp: i32, n: c_uint, m: c_uint, acc: c_uint, imm: i32) -> void {}

fn test_coproc_gcp_instr(a: i32) -> void {
    arm_cdp(0, 2, 3, 4, 5, 6);
    arm_cdp2(0, 2, 3, 4, 5, 6);
    arm_mcr(0, 0, a, 13, 0, 3);
    arm_mcr2(0, 0, a, 13, 0, 3);
    arm_mrc(0, 0, 13, 0, 3);
    arm_mrc2(0, 0, 13, 0, 3);
    arm_mcrr(0, 0, a, 0);
    arm_mcrr2(0, 0, a, 0);
    arm_mrrc(0, 0, 0);
    arm_mrrc2(0, 0, 0);
    arm_ldc(0, 2, a);
    arm_ldcl(0, 2, a);
    arm_ldc2(0, 2, a);
    arm_ldc2l(0, 2, a);
    arm_stc(0, 2, a);
    arm_stcl(0, 2, a);
    arm_stc2(0, 2, a);
    arm_stc2l(0, 2, a);
}

fn test_coproc(a: c_uint) -> void {
    arm_cx1(0, 0);
}

fn test_cx(a: c_uint, da: c_ulonglong, n: c_uint, m: c_uint) -> void {
    arm_cx1(0, 0);
    arm_cx1(0, 0);
    arm_cx1a(0, a, 0);
    arm_cx1a(0, a, 0);
    arm_cx1d(0, 0);
    arm_cx1d(0, 0);
    arm_cx1da(0, da, 0);
    arm_cx1da(0, da, 0);

    arm_cx2(0, n, 0);
    arm_cx2(0, n, 0);
    arm_cx2a(0, a, n, 0);
    arm_cx2a(0, a, n, 0);
    arm_cx2d(0, n, 0);
    arm_cx2d(0, n, 0);
    arm_cx2da(0, da, n, 0);
    arm_cx2da(0, da, n, 0);

    arm_cx3(0, n, m, 0);
    arm_cx3(0, n, m, 0);
    arm_cx3a(0, a, n, m, 0);
    arm_cx3a(0, a, n, m, 0);
    arm_cx3d(0, n, m, 0);
    arm_cx3d(0, n, m, 0);
    arm_cx3da(0, da, n, m, 0);
    arm_cx3da(0, da, n, m, 0);
}

fn test_vcxfp_u32(a: c_uint, n: c_uint, m: c_uint) -> void {
    arm_vcx1_u32(0, 0);
    arm_vcx1_u32(0, 0);
    arm_vcx1a_u32(0, a, 0);
    arm_vcx1a_u32(0, a, 0);

    arm_vcx2_u32(0, n, 0);
    arm_vcx2_u32(0, n, 0);
    arm_vcx2a_u32(0, a, n, 0);
    arm_vcx2a_u32(0, a, n, 0);

    arm_vcx3_u32(0, n, m, 0);
    arm_vcx3_u32(0, n, m, 0);
    arm_vcx3a_u32(0, a, n, m, 0);
    arm_vcx3a_u32(0, a, n, m, 0);
}

fn test_vcxfp_u64(a: c_ulonglong, n: c_ulonglong, m: c_ulonglong) -> void {
    arm_vcx1d_u64(0, 0);
    arm_vcx1d_u64(0, 0);
    arm_vcx1da_u64(0, a, 0);
    arm_vcx1da_u64(0, a, 0);

    arm_vcx2d_u64(0, n, 0);
    arm_vcx2d_u64(0, n, 0);
    arm_vcx2da_u64(0, a, n, 0);
    arm_vcx2da_u64(0, a, n, 0);

    arm_vcx3d_u64(0, n, m, 0);
    arm_vcx3d_u64(0, n, m, 0);
    arm_vcx3da_u64(0, a, n, m, 0);
    arm_vcx3da_u64(0, a, n, m, 0);
}

fn test_vcxq(a: c_uint, acc: c_uint, n: c_uint, m: c_uint) -> void {
    arm_vcx1q_u8(0, 0);
    arm_vcx1q_u8(0, 0);
    arm_vcx1qa(0, acc, 0);
    arm_vcx1qa(0, acc, 0);

    arm_vcx2q_u8(0, n, 0);
    arm_vcx2q_u8(0, n, 0);
    arm_vcx2q(0, n, 0);
    arm_vcx2q(0, n, 0);
    arm_vcx2qa(0, n, acc, 0);
    arm_vcx2qa(0, n, acc, 0);

    arm_vcx3q_u8(0, n, m, 0);
    arm_vcx3q_u8(0, n, m, 0);
    arm_vcx3q(0, n, m, 0);
    arm_vcx3q(0, n, m, 0);
    arm_vcx3qa(0, n, m, acc, 0);
    arm_vcx3qa(0, n, m, acc, 0);
}

fn main() -> i32 {
    test_coproc_gcp_instr(0);
    test_coproc(0);
    test_cx(0, 0, 0, 0);
    test_vcxfp_u32(0, 0, 0);
    test_vcxfp_u64(0, 0, 0);
    test_vcxq(0, 0, 0, 0);
    return 0;
}
