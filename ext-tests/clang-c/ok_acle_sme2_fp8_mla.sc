// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fp8-intrinsics/acle_sme2_fp8_mla.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that every SME2 FP8 mla intrinsic needs the
// sme,sme-f8f16 or sme,sme-f8f32 target features; each call is expected to be
// an error because the function only enables +sme. SafeC has no <arm_sme.h>, no
// SVE/matrix vectors, no streaming mode, no target features and no such
// intrinsics, so every operand type (uint32_t, svmfloat8_t, svmfloat8xN_t,
// fpm_t) becomes i32 and each intrinsic is a stub with the same operand list.
// The calls keep the same operands (lane index 0) so the file's shape is
// preserved and it checks clean. main is added for the run-mode area.
fn svmla_lane_za16_mf8_vg2x1_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_lane_za16_mf8_vg2x2_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_lane_za16_mf8_vg2x4_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_lane_za32_mf8_vg4x1_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_lane_za32_mf8_vg4x2_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_lane_za32_mf8_vg4x4_fpm(slice: i32, zn: i32, zm: i32, imm: i32, fpmr: i32) -> void {}

fn svmla_za16_mf8_vg2x1_fpm(slice: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmla_single_za16_mf8_vg2x2_fpm(slice: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmla_single_za16_mf8_vg2x4_fpm(slice: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmla_za32_mf8_vg4x1_fpm(slice: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmla_single_za32_mf8_vg4x2_fpm(slice: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmla_single_za32_mf8_vg4x4_fpm(slice: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmla_za16_mf8_vg2x2_fpm(slice: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmla_za16_mf8_vg2x4_fpm(slice: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmla_za32_mf8_vg4x2_fpm(slice: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn svmla_za32_mf8_vg4x4_fpm(slice: i32, zn: i32, zm: i32, fpmr: i32) -> void {}

fn test_svmla(slice: i32, zn: i32, znx2: i32, znx4: i32, fpmr: i32) -> void {
    svmla_lane_za16_mf8_vg2x1_fpm(slice, zn, zn, 0, fpmr);
    svmla_lane_za16_mf8_vg2x2_fpm(slice, znx2, zn, 0, fpmr);
    svmla_lane_za16_mf8_vg2x4_fpm(slice, znx4, zn, 0, fpmr);
    svmla_lane_za32_mf8_vg4x1_fpm(slice, zn, zn, 0, fpmr);
    svmla_lane_za32_mf8_vg4x2_fpm(slice, znx2, zn, 0, fpmr);
    svmla_lane_za32_mf8_vg4x4_fpm(slice, znx4, zn, 0, fpmr);

    svmla_za16_mf8_vg2x1_fpm(slice, zn, zn, fpmr);
    svmla_single_za16_mf8_vg2x2_fpm(slice, znx2, zn, fpmr);
    svmla_single_za16_mf8_vg2x4_fpm(slice, znx4, zn, fpmr);
    svmla_za32_mf8_vg4x1_fpm(slice, zn, zn, fpmr);
    svmla_single_za32_mf8_vg4x2_fpm(slice, znx2, zn, fpmr);
    svmla_single_za32_mf8_vg4x4_fpm(slice, znx4, zn, fpmr);

    svmla_za16_mf8_vg2x2_fpm(slice, znx2, znx2, fpmr);
    svmla_za16_mf8_vg2x4_fpm(slice, znx4, znx4, fpmr);
    svmla_za32_mf8_vg4x2_fpm(slice, znx2, znx2, fpmr);
    svmla_za32_mf8_vg4x4_fpm(slice, znx4, znx4, fpmr);
}

fn main() -> i32 {
    test_svmla(0, 0, 0, 0, 0);
    return 0;
}
