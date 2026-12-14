// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/saturating-multiply-by-scalar-and-widen.c
// tags: sema aarch64 neon
// review: ok
// c-note: upstream is a -verify matrix over two test functions
// (s16: vqdmull/vqdmulh/vqrdmulh lane/high/laneq families, max lane
// 3 or 7; s32: analogous families, max lane 1 or 3), each called at
// 0, max, -1 and max+1, the last two expecting "argument value is
// outside the valid range". SafeC has no NEON vector types and no
// immediate-range checking, so each intrinsic becomes a plain stub fn
// returning its lane argument, vector operands become i32
// descriptors, and a helper in_range(lane, max) encodes upstream's
// rule (0 <= lane <= max). The out-of-range error calls are dropped
// from the well-formed ok_ file and replaced by in_range checks in
// main; #include <arm_neon.h> is dropped. main is added (the C test
// has none) and sums representative valid calls (max per family):
// s16 contributes 9*3+9*7=90 and s32 contributes 9*1+9*3=36,
// total 126.
fn in_range(lane: i32, maxv: i32) -> i32 {
    if (lane < 0) { return 0; }
    if (lane > maxv) { return 0; }
    return 1;
}

fn vqdmull_lane_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmullh_lane_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmull_high_lane_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmull_laneq_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmullh_laneq_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmull_high_laneq_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulh_lane_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulhq_lane_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulhh_lane_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulh_laneq_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulhq_laneq_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulhh_laneq_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulh_lane_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulhq_lane_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulhh_lane_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulh_laneq_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulhq_laneq_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulhh_laneq_s16(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmull_lane_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulls_lane_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmull_high_lane_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmull_laneq_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulls_laneq_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmull_high_laneq_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulh_lane_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulhq_lane_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulhs_lane_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulh_laneq_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulhq_laneq_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqdmulhs_laneq_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulh_lane_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulhq_lane_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulhs_lane_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulh_laneq_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulhq_laneq_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }
fn vqrdmulhs_laneq_s32(a: i32, b: i32, lane: i32) -> i32 { return lane; }

fn main() -> i32 {
    var bad: i32 = 0;
    var sum: i32 = 0;
    sum += vqdmull_lane_s16(0, 0, 3);
    sum += vqdmullh_lane_s16(0, 0, 3);
    sum += vqdmull_high_lane_s16(0, 0, 3);
    sum += vqdmull_laneq_s16(0, 0, 7);
    sum += vqdmullh_laneq_s16(0, 0, 7);
    sum += vqdmull_high_laneq_s16(0, 0, 7);
    sum += vqdmulh_lane_s16(0, 0, 3);
    sum += vqdmulhq_lane_s16(0, 0, 3);
    sum += vqdmulhh_lane_s16(0, 0, 3);
    sum += vqdmulh_laneq_s16(0, 0, 7);
    sum += vqdmulhq_laneq_s16(0, 0, 7);
    sum += vqdmulhh_laneq_s16(0, 0, 7);
    sum += vqrdmulh_lane_s16(0, 0, 3);
    sum += vqrdmulhq_lane_s16(0, 0, 3);
    sum += vqrdmulhh_lane_s16(0, 0, 3);
    sum += vqrdmulh_laneq_s16(0, 0, 7);
    sum += vqrdmulhq_laneq_s16(0, 0, 7);
    sum += vqrdmulhh_laneq_s16(0, 0, 7);
    sum += vqdmull_lane_s32(0, 0, 1);
    sum += vqdmulls_lane_s32(0, 0, 1);
    sum += vqdmull_high_lane_s32(0, 0, 1);
    sum += vqdmull_laneq_s32(0, 0, 3);
    sum += vqdmulls_laneq_s32(0, 0, 3);
    sum += vqdmull_high_laneq_s32(0, 0, 3);
    sum += vqdmulh_lane_s32(0, 0, 1);
    sum += vqdmulhq_lane_s32(0, 0, 1);
    sum += vqdmulhs_lane_s32(0, 0, 1);
    sum += vqdmulh_laneq_s32(0, 0, 3);
    sum += vqdmulhq_laneq_s32(0, 0, 3);
    sum += vqdmulhs_laneq_s32(0, 0, 3);
    sum += vqrdmulh_lane_s32(0, 0, 1);
    sum += vqrdmulhq_lane_s32(0, 0, 1);
    sum += vqrdmulhs_lane_s32(0, 0, 1);
    sum += vqrdmulh_laneq_s32(0, 0, 3);
    sum += vqrdmulhq_laneq_s32(0, 0, 3);
    sum += vqrdmulhs_laneq_s32(0, 0, 3);
    if (in_range(-1, 3) != 0) { bad += 1; }
    if (in_range(4, 3) != 0) { bad += 1; }
    if (in_range(8, 7) != 0) { bad += 1; }
    if (in_range(2, 1) != 0) { bad += 1; }
    if (in_range(4, 3) != 0) { bad += 1; }
    if (sum != 126) { bad += 1; }
    if (in_range(0, 3) != 1) { bad += 1; }
    if (in_range(7, 7) != 1) { bad += 1; }
    if (in_range(1, 1) != 1) { bad += 1; }
    return bad;
}
