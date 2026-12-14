// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/dotprod.c
// tags: sema aarch64 neon
// review: ok
// c-note: upstream -verify matrix: vdot/vdotq/vdot_lane/vdot_laneq and
// _s32/_f32_f16 variants over uint/int/float NEON types, lane immediates
// in-range (0..1 for x8 operands, 0..3 for x16) vs out-of-range (-1,2/4)
// expecting "argument value outside the valid range". SafeC has no NEON
// vector types and no intrinsics, so following ok_aarch64-sve-vector-
// compare-ops.sc each vector is an i32 descriptor (lane count) and each
// intrinsic is a stub returning 1 iff the lane immediate is in range
// (0..hi), 0 otherwise; the valid-range dimension is kept per call shape:
// lane (x8 second operand) hi=1, laneq (x16) hi=3, for u32/s32/f32_f16.
// main added for run mode (C has none); calls with the upstream expected-
// error immediates are checked for the 0 verdict instead of diagnosed.
fn vdot_lane_u32(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 1) { return 1; }
    return 0;
}
fn vdotq_laneq_u32(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 3) { return 1; }
    return 0;
}
fn vdot_laneq_u32(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 3) { return 1; }
    return 0;
}
fn vdotq_lane_u32(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 1) { return 1; }
    return 0;
}
fn vdot_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 1) { return 1; }
    return 0;
}
fn vdotq_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 3) { return 1; }
    return 0;
}
fn vdot_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 3) { return 1; }
    return 0;
}
fn vdotq_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 1) { return 1; }
    return 0;
}
fn vdot_lane_f32_f16(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 1) { return 1; }
    return 0;
}
fn vdot_laneq_f32_f16(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 3) { return 1; }
    return 0;
}
fn vdotq_lane_f32_f16(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 1) { return 1; }
    return 0;
}
fn vdotq_laneq_f32_f16(a: i32, b: i32, c: i32, lane: i32) -> i32 {
    if (lane >= 0 && lane <= 3) { return 1; }
    return 0;
}
fn test_dot_product_u32(u8x8: i32, u32x2: i32, u8x16: i32, u32x4: i32) -> i32 {
    var bad: i32 = 0;
    if (vdot_lane_u32(u32x2, u8x8, u8x8, 0) != 1) { bad += 1; }
    if (vdot_lane_u32(u32x2, u8x8, u8x8, 1) != 1) { bad += 1; }
    if (vdot_lane_u32(u32x2, u8x8, u8x8, -1) != 0) { bad += 1; }
    if (vdot_lane_u32(u32x2, u8x8, u8x8, 2) != 0) { bad += 1; }
    if (vdotq_laneq_u32(u32x4, u8x16, u8x16, 0) != 1) { bad += 1; }
    if (vdotq_laneq_u32(u32x4, u8x16, u8x16, 3) != 1) { bad += 1; }
    if (vdotq_laneq_u32(u32x4, u8x16, u8x16, -1) != 0) { bad += 1; }
    if (vdotq_laneq_u32(u32x4, u8x16, u8x16, 4) != 0) { bad += 1; }
    if (vdot_laneq_u32(u32x2, u8x8, u8x16, 0) != 1) { bad += 1; }
    if (vdot_laneq_u32(u32x2, u8x8, u8x16, 3) != 1) { bad += 1; }
    if (vdot_laneq_u32(u32x2, u8x8, u8x16, -1) != 0) { bad += 1; }
    if (vdot_laneq_u32(u32x2, u8x8, u8x16, 4) != 0) { bad += 1; }
    if (vdotq_lane_u32(u32x4, u8x16, u8x8, 0) != 1) { bad += 1; }
    if (vdotq_lane_u32(u32x4, u8x16, u8x8, 1) != 1) { bad += 1; }
    if (vdotq_lane_u32(u32x4, u8x16, u8x8, -1) != 0) { bad += 1; }
    if (vdotq_lane_u32(u32x4, u8x16, u8x8, 2) != 0) { bad += 1; }
    return bad;
}
fn test_dot_product_s32(i32x2: i32, i8x16: i32, i8x8: i32, i32x4: i32) -> i32 {
    var bad: i32 = 0;
    if (vdot_lane_s32(i32x2, i8x8, i8x8, 0) != 1) { bad += 1; }
    if (vdot_lane_s32(i32x2, i8x8, i8x8, 1) != 1) { bad += 1; }
    if (vdot_lane_s32(i32x2, i8x8, i8x8, -1) != 0) { bad += 1; }
    if (vdot_lane_s32(i32x2, i8x8, i8x8, 2) != 0) { bad += 1; }
    if (vdotq_laneq_s32(i32x4, i8x16, i8x16, 0) != 1) { bad += 1; }
    if (vdotq_laneq_s32(i32x4, i8x16, i8x16, 3) != 1) { bad += 1; }
    if (vdotq_laneq_s32(i32x4, i8x16, i8x16, -1) != 0) { bad += 1; }
    if (vdotq_laneq_s32(i32x4, i8x16, i8x16, 4) != 0) { bad += 1; }
    if (vdot_laneq_s32(i32x2, i8x8, i8x16, 0) != 1) { bad += 1; }
    if (vdot_laneq_s32(i32x2, i8x8, i8x16, 3) != 1) { bad += 1; }
    if (vdot_laneq_s32(i32x2, i8x8, i8x16, -1) != 0) { bad += 1; }
    if (vdot_laneq_s32(i32x2, i8x8, i8x16, 4) != 0) { bad += 1; }
    if (vdotq_lane_s32(i32x4, i8x16, i8x8, 0) != 1) { bad += 1; }
    if (vdotq_lane_s32(i32x4, i8x16, i8x8, 1) != 1) { bad += 1; }
    if (vdotq_lane_s32(i32x4, i8x16, i8x8, -1) != 0) { bad += 1; }
    if (vdotq_lane_s32(i32x4, i8x16, i8x8, 2) != 0) { bad += 1; }
    return bad;
}
fn test_dot_product_f32_f16(r2: i32, r4: i32, h4: i32, h8: i32) -> i32 {
    var bad: i32 = 0;
    if (vdot_lane_f32_f16(r2, h4, h4, -1) != 0) { bad += 1; }
    if (vdot_lane_f32_f16(r2, h4, h4, 2) != 0) { bad += 1; }
    if (vdot_laneq_f32_f16(r2, h4, h8, -1) != 0) { bad += 1; }
    if (vdot_laneq_f32_f16(r2, h4, h8, 4) != 0) { bad += 1; }
    if (vdotq_lane_f32_f16(r4, h8, h4, -1) != 0) { bad += 1; }
    if (vdotq_lane_f32_f16(r4, h8, h4, 2) != 0) { bad += 1; }
    if (vdotq_laneq_f32_f16(r4, h8, h8, -1) != 0) { bad += 1; }
    if (vdotq_laneq_f32_f16(r4, h8, h8, 4) != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_dot_product_u32(8, 2, 16, 4);
    bad += test_dot_product_s32(2, 16, 8, 4);
    bad += test_dot_product_f32_f16(2, 4, 4, 8);
    return bad;
}
