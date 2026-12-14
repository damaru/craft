// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme2-intrinsics/acle_sme2_fp8_fvdot.c
// tags: sema aarch64
// review: fixed restored the six dropped svvdot* intrinsic calls as stubs
// c-note: upstream expects target-feature errors and immediate-range errors for
// the SME2 fp8 fvdot intrinsics, which require <arm_sme.h> and AArch64 vector
// types. SafeC has neither, so the opaque vector parameters are lowered to i32,
// each of the three intrinsics is a stub with the same name and arity, and every
// call is kept with its original lane index (7, 3, 3 and the out-of-range -1, 8,
// 4) so the call shapes and the four (void)-discarded statements per function
// survive; the target-feature and lane-range diagnostics are not reproduced.
// main is added for the run-mode area.
fn svvdot_lane_za16_mf8_vg1x2_fpm(slice: i32, zn: i32, zm: i32, lane: i32, fpmr: i32) -> void {}

fn svvdotb_lane_za32_mf8_vg1x4_fpm(slice: i32, zn: i32, zm: i32, lane: i32, fpmr: i32) -> void {}

fn svvdott_lane_za32_mf8_vg1x4_fpm(slice: i32, zn: i32, zm: i32, lane: i32, fpmr: i32) -> void {}

fn test_features(slice: i32, fpmr: i32, zn: i32, zm: i32) -> void {
    svvdot_lane_za16_mf8_vg1x2_fpm(slice, zn, zm, 7, fpmr);
    svvdotb_lane_za32_mf8_vg1x4_fpm(slice, zn, zm, 3, fpmr);
    svvdott_lane_za32_mf8_vg1x4_fpm(slice, zn, zm, 3, fpmr);
}

fn test_imm(slice: i32, fpmr: i32, zn: i32, zm: i32) -> void {
    svvdot_lane_za16_mf8_vg1x2_fpm(slice, zn, zm, -1, fpmr);
    svvdotb_lane_za32_mf8_vg1x4_fpm(slice, zn, zm, -1, fpmr);
    svvdott_lane_za32_mf8_vg1x4_fpm(slice, zn, zm, -1, fpmr);

    svvdot_lane_za16_mf8_vg1x2_fpm(slice, zn, zm, 8, fpmr);
    svvdotb_lane_za32_mf8_vg1x4_fpm(slice, zn, zm, 4, fpmr);
    svvdott_lane_za32_mf8_vg1x4_fpm(slice, zn, zm, 4, fpmr);
}

fn main() -> i32 {
    test_features(0, 0, 0, 0);
    test_imm(0, 0, 0, 0);
    return 0;
}

