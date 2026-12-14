// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/saturating-multiply-accumulate.c
// tags: sema aarch64 neon
// review: ok
// c-note: upstream is a -verify matrix over two test functions
// (s16: 12 vqdmlal/vqdmlsl lane/high/laneq families with max lane 3
// or 7; s32: 12 analogous families with max lane 1 or 3), each called
// at 0, max, -1 and max+1, the last two expecting "argument value is
// outside the valid range". SafeC has no NEON vector types (int16x4_t
// etc. have no form; vector/array returns are invalid here too) and
// no immediate-range checking, so each intrinsic becomes a plain stub
// fn returning its lane argument, vector operands become i32
// descriptors, and a helper in_range(lane, max) encodes upstream's
// rule (0 <= lane <= max). The out-of-range error calls are dropped
// from the well-formed ok_ file and replaced by in_range checks in
// main; #include <arm_neon.h> is dropped. main is added (the C test
// has none) and sums representative valid calls: s16 lanes
// 0+3+3+0+7+0+7+3+0+3+7+0+7=40 and s32 lanes
// 1+0+1+3+0+3+1+0+1+3+0+3=16, total 56.
fn in_range(lane: i32, maxv: i32) -> i32 {
    if (lane < 0) { return 0; }
    if (lane > maxv) { return 0; }
    return 1;
}

fn vqdmlal_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlalh_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlal_high_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlal_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlalh_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlal_high_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlsl_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlslh_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlsl_high_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlsl_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlslh_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlsl_high_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlal_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlals_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlal_high_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlal_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlals_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlal_high_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlsl_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlsls_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlsl_high_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlsl_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlsls_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqdmlsl_high_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }

fn main() -> i32 {
    var bad: i32 = 0;
    var sum: i32 = 0;
    sum += vqdmlal_lane_s16(0, 0, 0, 0);
    sum += vqdmlal_lane_s16(0, 0, 0, 3);
    sum += vqdmlalh_lane_s16(0, 0, 0, 3);
    sum += vqdmlal_high_lane_s16(0, 0, 0, 0);
    sum += vqdmlal_laneq_s16(0, 0, 0, 7);
    sum += vqdmlalh_laneq_s16(0, 0, 0, 0);
    sum += vqdmlal_high_laneq_s16(0, 0, 0, 7);
    sum += vqdmlsl_lane_s16(0, 0, 0, 3);
    sum += vqdmlslh_lane_s16(0, 0, 0, 0);
    sum += vqdmlsl_high_lane_s16(0, 0, 0, 3);
    sum += vqdmlsl_laneq_s16(0, 0, 0, 7);
    sum += vqdmlslh_laneq_s16(0, 0, 0, 0);
    sum += vqdmlsl_high_laneq_s16(0, 0, 0, 7);
    sum += vqdmlal_lane_s32(0, 0, 0, 1);
    sum += vqdmlals_lane_s32(0, 0, 0, 0);
    sum += vqdmlal_high_lane_s32(0, 0, 0, 1);
    sum += vqdmlal_laneq_s32(0, 0, 0, 3);
    sum += vqdmlals_laneq_s32(0, 0, 0, 0);
    sum += vqdmlal_high_laneq_s32(0, 0, 0, 3);
    sum += vqdmlsl_lane_s32(0, 0, 0, 1);
    sum += vqdmlsls_lane_s32(0, 0, 0, 0);
    sum += vqdmlsl_high_lane_s32(0, 0, 0, 1);
    sum += vqdmlsl_laneq_s32(0, 0, 0, 3);
    sum += vqdmlsls_laneq_s32(0, 0, 0, 0);
    sum += vqdmlsl_high_laneq_s32(0, 0, 0, 3);
    if (in_range(-1, 3) != 0) { bad += 1; }
    if (in_range(4, 3) != 0) { bad += 1; }
    if (in_range(8, 7) != 0) { bad += 1; }
    if (in_range(2, 1) != 0) { bad += 1; }
    if (in_range(4, 3) != 0) { bad += 1; }
    if (sum != 56) { bad += 1; }
    if (in_range(0, 3) != 1) { bad += 1; }
    if (in_range(3, 3) != 1) { bad += 1; }
    if (in_range(7, 7) != 1) { bad += 1; }
    if (in_range(1, 1) != 1) { bad += 1; }
    if (in_range(3, 3) != 1) { bad += 1; }
    return bad;
}
