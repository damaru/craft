// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve2-intrinsics/acle_sve2_fp8.c
// tags: sema aarch64
// review: ok
// c-note: upstream expects a "needs target feature ..." error on every call,
// and an "argument value ... outside the valid range" error for the -1 lane
// indices in test_imm_range. arm_sve.h is not in the supported header set and
// SafeC has no SVE/FP8 vector types, so every vector argument (and fpm_t) is
// modelled as an i32 scalar; a stub named after each intrinsic (grouped by
// argument count) keeps the calls well formed, and svcreate2/svundef_* are
// small value helpers. The target-feature and lane-range diagnostics are not
// reproduced. The lane index stays an i32, including -1. main is added for the
// run-mode area.
fn svundef_bf16() -> i32 { return 0; }

fn svundef_f16() -> i32 { return 0; }

fn svundef_f32() -> i32 { return 0; }

fn svcreate2(a: i32, b: i32) -> i32 { return a; }

fn svcvt1_bf16_mf8_fpm(a: i32, fpm: i32) -> void {}

fn svcvt2_bf16_mf8_fpm(a: i32, fpm: i32) -> void {}

fn svcvtlt1_bf16_mf8_fpm(a: i32, fpm: i32) -> void {}

fn svcvtlt2_bf16_mf8_fpm(a: i32, fpm: i32) -> void {}

fn svcvt1_f16_mf8_fpm(a: i32, fpm: i32) -> void {}

fn svcvt2_f16_mf8_fpm(a: i32, fpm: i32) -> void {}

fn svcvtlt1_f16_mf8_fpm(a: i32, fpm: i32) -> void {}

fn svcvtlt2_f16_mf8_fpm(a: i32, fpm: i32) -> void {}

fn svcvtn_mf8_bf16_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvtn_mf8_f16_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvtnb_mf8_f32_x2_fpm(a: i32, fpm: i32) -> void {}

fn svcvtnt_mf8_f32_x2_fpm(a: i32, b: i32, fpm: i32) -> void {}

fn svdot_f32_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svdot_n_f32_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svdot_f16_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svdot_n_f16_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlalb_f16_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlalb_n_f16_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlalt_f16_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlalt_n_f16_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlallbb_f32_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlallbb_n_f32_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlallbt_f32_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlallbt_n_f32_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlalltb_f32_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlalltb_n_f32_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlalltt_f32_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svmlalltt_n_f32_mf8_fpm(a: i32, b: i32, c: i32, fpm: i32) -> void {}

fn svdot_lane_f32_mf8_fpm(a: i32, b: i32, c: i32, l: i32, fpm: i32) -> void {}

fn svdot_lane_f16_mf8_fpm(a: i32, b: i32, c: i32, l: i32, fpm: i32) -> void {}

fn svmlalb_lane_f16_mf8_fpm(a: i32, b: i32, c: i32, l: i32, fpm: i32) -> void {}

fn svmlalt_lane_f16_mf8_fpm(a: i32, b: i32, c: i32, l: i32, fpm: i32) -> void {}

fn svmlallbb_lane_f32_mf8_fpm(a: i32, b: i32, c: i32, l: i32, fpm: i32) -> void {}

fn svmlallbt_lane_f32_mf8_fpm(a: i32, b: i32, c: i32, l: i32, fpm: i32) -> void {}

fn svmlalltb_lane_f32_mf8_fpm(a: i32, b: i32, c: i32, l: i32, fpm: i32) -> void {}

fn svmlalltt_lane_f32_mf8_fpm(a: i32, b: i32, c: i32, l: i32, fpm: i32) -> void {}

fn test_features(zn: i32, zm: i32, x: i32, fpm: i32) -> void {
    svcvt1_bf16_mf8_fpm(zn, fpm);
    svcvt2_bf16_mf8_fpm(zn, fpm);
    svcvtlt1_bf16_mf8_fpm(zn, fpm);
    svcvtlt2_bf16_mf8_fpm(zn, fpm);
    svcvt1_f16_mf8_fpm(zn, fpm);
    svcvt2_f16_mf8_fpm(zn, fpm);
    svcvtlt1_f16_mf8_fpm(zn, fpm);
    svcvtlt2_f16_mf8_fpm(zn, fpm);

    svcvtn_mf8_bf16_x2_fpm(svcreate2(svundef_bf16(), svundef_bf16()), fpm);
    svcvtn_mf8_f16_x2_fpm(svcreate2(svundef_f16(), svundef_f16()), fpm);
    svcvtnb_mf8_f32_x2_fpm(svcreate2(svundef_f32(), svundef_f32()), fpm);
    svcvtnt_mf8_f32_x2_fpm(zn, svcreate2(svundef_f32(), svundef_f32()), fpm);

    svdot_f32_mf8_fpm(svundef_f32(), zn, zm, fpm);
    svdot_n_f32_mf8_fpm(svundef_f32(), zn, x, fpm);
    svdot_f16_mf8_fpm(svundef_f16(), zn, zm, fpm);
    svdot_n_f16_mf8_fpm(svundef_f16(), zn, x, fpm);
    svdot_lane_f32_mf8_fpm(svundef_f32(), zn, zm, 3, fpm);
    svdot_lane_f16_mf8_fpm(svundef_f16(), zn, zm, 7, fpm);

    svmlalb_f16_mf8_fpm(svundef_f16(), zn, zm, fpm);
    svmlalb_n_f16_mf8_fpm(svundef_f16(), zn, x, fpm);
    svmlalt_f16_mf8_fpm(svundef_f16(), zn, zm, fpm);
    svmlalt_n_f16_mf8_fpm(svundef_f16(), zn, x, fpm);
    svmlalb_lane_f16_mf8_fpm(svundef_f16(), zn, zm, 7, fpm);
    svmlalt_lane_f16_mf8_fpm(svundef_f16(), zn, zm, 7, fpm);
    svmlallbb_f32_mf8_fpm(svundef_f32(), zn, zm, fpm);
    svmlallbb_n_f32_mf8_fpm(svundef_f32(), zn, x, fpm);
    svmlallbt_f32_mf8_fpm(svundef_f32(), zn, zm, fpm);
    svmlallbt_n_f32_mf8_fpm(svundef_f32(), zn, x, fpm);
    svmlalltb_f32_mf8_fpm(svundef_f32(), zn, zm, fpm);
    svmlalltb_n_f32_mf8_fpm(svundef_f32(), zn, x, fpm);
    svmlalltt_f32_mf8_fpm(svundef_f32(), zn, zm, fpm);
    svmlalltt_n_f32_mf8_fpm(svundef_f32(), zn, x, fpm);
    svmlallbb_lane_f32_mf8_fpm(svundef_f32(), zn, zm, 7, fpm);
    svmlallbt_lane_f32_mf8_fpm(svundef_f32(), zn, zm, 7, fpm);
    svmlalltb_lane_f32_mf8_fpm(svundef_f32(), zn, zm, 7, fpm);
    svmlalltt_lane_f32_mf8_fpm(svundef_f32(), zn, zm, 7, fpm);
}

fn test_imm_range(zn: i32, zm: i32, fpm: i32) -> void {
    svdot_lane_f32_mf8_fpm(svundef_f32(), zn, zm, -1, fpm);
    svdot_lane_f16_mf8_fpm(svundef_f16(), zn, zm, -1, fpm);

    svmlalb_lane_f16_mf8_fpm(svundef_f16(), zn, zm, -1, fpm);
    svmlalt_lane_f16_mf8_fpm(svundef_f16(), zn, zm, -1, fpm);
    svmlallbb_lane_f32_mf8_fpm(svundef_f32(), zn, zm, -1, fpm);
    svmlallbt_lane_f32_mf8_fpm(svundef_f32(), zn, zm, -1, fpm);
    svmlalltb_lane_f32_mf8_fpm(svundef_f32(), zn, zm, -1, fpm);
    svmlalltt_lane_f32_mf8_fpm(svundef_f32(), zn, zm, -1, fpm);
}

fn main() -> i32 {
    test_features(1, 2, 3, 4);
    test_imm_range(1, 2, 3);
    return 0;
}
