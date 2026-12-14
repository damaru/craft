// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme2-intrinsics/acle_sme2_fp8_fdot.c
// tags: sema aarch64
// review: ok
// c-note: The upstream file expects `needs target feature sme,sme-f8f16` /
// `sme-f8f32` errors and out-of-range lane errors for these SME2 fp8 dot
// intrinsics. SafeC has no AArch64 scalable-vector types or ACLE intrinsics, so
// each sv type is an i32 alias and each intrinsic is a stand-in fn with the same
// name and arity. The uint32_t/uint64_t slice and fpmr arguments are i32; the
// lane arguments (-1, 4, 8) stay as ordinary i32 values so the out-of-range call
// shapes are preserved. The `__arm_streaming __arm_inout("za")` attributes are
// dropped. main is added.
type svmfloat8_t = i32;
type svmfloat8x2_t = i32;
type svmfloat8x4_t = i32;

fn svdot_lane_za32_mf8_vg1x2_fpm(slice: i32, f8x2: svmfloat8x2_t, f8: svmfloat8_t, lane: i32, fpmr: i32) -> void {
}

fn svdot_lane_za32_mf8_vg1x4_fpm(slice: i32, f8x4: svmfloat8x4_t, f8: svmfloat8_t, lane: i32, fpmr: i32) -> void {
}

fn svdot_lane_za16_mf8_vg1x2_fpm(slice: i32, f8x2: svmfloat8x2_t, f8: svmfloat8_t, lane: i32, fpmr: i32) -> void {
}

fn svdot_lane_za16_mf8_vg1x4_fpm(slice: i32, f8x4: svmfloat8x4_t, f8: svmfloat8_t, lane: i32, fpmr: i32) -> void {
}

fn svdot_single_za32_mf8_vg1x2_fpm(slice: i32, f8x2: svmfloat8x2_t, f8: svmfloat8_t, fpmr: i32) -> void {
}

fn svdot_single_za32_mf8_vg1x4_fpm(slice: i32, f8x4: svmfloat8x4_t, f8: svmfloat8_t, fpmr: i32) -> void {
}

fn svdot_za32_mf8_vg1x2_fpm(slice: i32, f8x2: svmfloat8x2_t, f8x2b: svmfloat8x2_t, fpmr: i32) -> void {
}

fn svdot_za32_mf8_vg1x4_fpm(slice: i32, f8x4: svmfloat8x4_t, f8x4b: svmfloat8x4_t, fpmr: i32) -> void {
}

fn svdot_single_za16_mf8_vg1x2_fpm(slice: i32, f8x2: svmfloat8x2_t, f8: svmfloat8_t, fpmr: i32) -> void {
}

fn svdot_single_za16_mf8_vg1x4_fpm(slice: i32, f8x4: svmfloat8x4_t, f8: svmfloat8_t, fpmr: i32) -> void {
}

fn svdot_za16_mf8_vg1x2_fpm(slice: i32, f8x2: svmfloat8x2_t, f8x2b: svmfloat8x2_t, fpmr: i32) -> void {
}

fn svdot_za16_mf8_vg1x4_fpm(slice: i32, f8x4: svmfloat8x4_t, f8x4b: svmfloat8x4_t, fpmr: i32) -> void {
}

fn test_features(slice: i32, f8: svmfloat8_t, f8x2: svmfloat8x2_t, f8x4: svmfloat8x4_t, fpmr: i32) -> void {
    svdot_lane_za32_mf8_vg1x2_fpm(slice, f8x2, f8, 3, fpmr);
    svdot_lane_za32_mf8_vg1x4_fpm(slice, f8x4, f8, 3, fpmr);
    svdot_lane_za16_mf8_vg1x2_fpm(slice, f8x2, f8, 3, fpmr);
    svdot_lane_za16_mf8_vg1x4_fpm(slice, f8x4, f8, 3, fpmr);
    svdot_single_za32_mf8_vg1x2_fpm(slice, f8x2, f8, fpmr);
    svdot_single_za32_mf8_vg1x4_fpm(slice, f8x4, f8, fpmr);
    svdot_za32_mf8_vg1x2_fpm(slice, f8x2, f8x2, fpmr);
    svdot_za32_mf8_vg1x4_fpm(slice, f8x4, f8x4, fpmr);
    svdot_single_za16_mf8_vg1x2_fpm(slice, f8x2, f8, fpmr);
    svdot_single_za16_mf8_vg1x4_fpm(slice, f8x4, f8, fpmr);
    svdot_za16_mf8_vg1x2_fpm(slice, f8x2, f8x2, fpmr);
    svdot_za16_mf8_vg1x4_fpm(slice, f8x4, f8x4, fpmr);
}

fn test_imm(slice: i32, f8: svmfloat8_t, f8x2: svmfloat8x2_t, f8x4: svmfloat8x4_t, fpmr: i32) -> void {
    svdot_lane_za32_mf8_vg1x2_fpm(slice, f8x2, f8, -1, fpmr);
    svdot_lane_za32_mf8_vg1x4_fpm(slice, f8x4, f8, -1, fpmr);
    svdot_lane_za16_mf8_vg1x2_fpm(slice, f8x2, f8, -1, fpmr);
    svdot_lane_za16_mf8_vg1x4_fpm(slice, f8x4, f8, -1, fpmr);

    svdot_lane_za32_mf8_vg1x2_fpm(slice, f8x2, f8, 4, fpmr);
    svdot_lane_za32_mf8_vg1x4_fpm(slice, f8x4, f8, 4, fpmr);
    svdot_lane_za16_mf8_vg1x2_fpm(slice, f8x2, f8, 8, fpmr);
    svdot_lane_za16_mf8_vg1x4_fpm(slice, f8x4, f8, 8, fpmr);
}

fn main() -> i32 {
    test_features(0, 0, 0, 0, 0);
    test_imm(0, 0, 0, 0, 0);
    return 0;
}
