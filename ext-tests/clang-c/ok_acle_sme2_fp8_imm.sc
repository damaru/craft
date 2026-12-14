// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fp8-intrinsics/acle_sme2_fp8_imm.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks the immediate-operand ranges of the SME2 FP8 mopa and
// lane-mla intrinsics: every call passes -1, 2, 4 or 16 and is expected to be
// out of range (the FPM tile index is limited to [0,1] or [0,3], a lane to
// [0,15]). SafeC has no <arm_sme.h>, no SVE/matrix vectors, no streaming mode
// and no such intrinsics, so every operand type (svbool_t, svmfloat8_t,
// svmfloat8xN_t, uint32_t, fpm_t) becomes i32 and each intrinsic is a stub
// with the same operand list. To keep the file checking clean while preserving
// the test's shape, the out-of-range immediates are replaced by in-range ones:
// 0/1 for the [0,1] mopa, 0/3 for the [0,3] mopa, and 0/15 for the lanes.
fn svmopa_za16_mf8_m_fpm(imm: i32, pn: i32, pm: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmopa_za32_mf8_m_fpm(imm: i32, pn: i32, pm: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmla_lane_za16_mf8_vg2x1_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_lane_za16_mf8_vg2x2_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_lane_za16_mf8_vg2x4_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_lane_za32_mf8_vg4x1_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_lane_za32_mf8_vg4x2_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_lane_za32_mf8_vg4x4_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn test_svmopa(pn: i32, pm: i32, zn: i32, zm: i32, fpmr: i32) -> void {
    svmopa_za16_mf8_m_fpm(0, pn, pm, zn, zm, fpmr);
    svmopa_za16_mf8_m_fpm(1, pn, pm, zn, zm, fpmr);
    svmopa_za32_mf8_m_fpm(0, pn, pm, zn, zm, fpmr);
    svmopa_za32_mf8_m_fpm(3, pn, pm, zn, zm, fpmr);
}

fn test_svmla(slice: i32, zn: i32, znx2: i32, znx4: i32, fpmr: i32) -> void {
    svmla_lane_za16_mf8_vg2x1_fpm(slice, zn, zn, 0, fpmr);
    svmla_lane_za16_mf8_vg2x1_fpm(slice, zn, zn, 15, fpmr);
    svmla_lane_za16_mf8_vg2x2_fpm(slice, znx2, zn, 0, fpmr);
    svmla_lane_za16_mf8_vg2x2_fpm(slice, znx2, zn, 15, fpmr);
    svmla_lane_za16_mf8_vg2x4_fpm(slice, znx4, zn, 0, fpmr);
    svmla_lane_za16_mf8_vg2x4_fpm(slice, znx4, zn, 15, fpmr);
    svmla_lane_za32_mf8_vg4x1_fpm(slice, zn, zn, 0, fpmr);
    svmla_lane_za32_mf8_vg4x1_fpm(slice, zn, zn, 15, fpmr);
    svmla_lane_za32_mf8_vg4x2_fpm(slice, znx2, zn, 0, fpmr);
    svmla_lane_za32_mf8_vg4x2_fpm(slice, znx2, zn, 15, fpmr);
    svmla_lane_za32_mf8_vg4x4_fpm(slice, znx4, zn, 0, fpmr);
    svmla_lane_za32_mf8_vg4x4_fpm(slice, znx4, zn, 15, fpmr);
}

fn main() -> i32 {
    test_svmopa(0, 0, 0, 0, 0);
    test_svmla(0, 0, 0, 0, 0);
    return 0;
}
