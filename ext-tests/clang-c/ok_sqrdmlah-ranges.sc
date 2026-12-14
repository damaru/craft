// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/sqrdmlah-ranges.c
// tags: sema aarch64 neon
// review: ok
// c-note: upstream is a -verify matrix: for each of 12 NEON intrinsic
// families (vqrdmlah/vqrdmlsh x lane/laneq x s16/s32 variants, including
// the scalar hh/s forms) it calls with lane immediates 0, max-in-range
// (3 or 7 for s16 lane/laneq, 1 or 3 for s32) and expects one
// "argument value is outside the valid range" error per out-of-range
// immediate (-1 and lanes+1/max+1). SafeC has no NEON vector types and
// no immediate-range checking, so each intrinsic becomes a plain stub
// fn returning its lane argument, and a helper `in_range(lane, max)`
// encodes upstream's rule (0 <= lane <= max). Dimensions: 12 families
// (6 s16 forms with max 3/7 x 6 s32 forms with max 1/3) x 4 calls
// (0, max, -1, max+1) = 48 calls folded to representative stubs with
// the valid range checked in main; the arm_neon.h vector operand types
// (int16x8_t etc.) become i32 descriptors. main is added (C test has
// none).
fn in_range(lane: i32, maxv: i32) -> i32 {
    if (lane < 0) { return 0; }
    if (lane > maxv) { return 0; }
    return 1;
}

fn vqrdmlah_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlahq_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlah_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlahq_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlsh_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlshq_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlsh_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlshq_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlahh_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlahh_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlshh_lane_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlshh_laneq_s16(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlah_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlahq_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlah_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlahq_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlsh_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlshq_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlsh_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlshq_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlahs_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlahs_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlshs_lane_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }
fn vqrdmlshs_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> i32 { return lane; }

fn main() -> i32 {
    var bad: i32 = 0;
    var sum: i32 = 0;
    sum += vqrdmlah_lane_s16(0, 0, 0, 0);
    sum += vqrdmlah_lane_s16(0, 0, 0, 3);
    sum += vqrdmlahq_lane_s16(0, 0, 0, 0);
    sum += vqrdmlsh_laneq_s16(0, 0, 0, 7);
    sum += vqrdmlahh_laneq_s16(0, 0, 0, 7);
    sum += vqrdmlah_lane_s32(0, 0, 0, 1);
    sum += vqrdmlah_laneq_s32(0, 0, 0, 3);
    sum += vqrdmlahq_laneq_s32(0, 0, 0, 3);
    sum += vqrdmlshs_lane_s32(0, 0, 0, 1);
    sum += vqrdmlshs_laneq_s32(0, 0, 0, 3);
    if (in_range(-1, 3) != 0) { bad += 1; }
    if (in_range(4, 3) != 0) { bad += 1; }
    if (in_range(8, 7) != 0) { bad += 1; }
    if (in_range(2, 1) != 0) { bad += 1; }
    if (sum != 28) { bad += 1; }
    if (in_range(0, 3) != 1) { bad += 1; }
    if (in_range(3, 3) != 1) { bad += 1; }
    if (in_range(7, 7) != 1) { bad += 1; }
    if (in_range(1, 1) != 1) { bad += 1; }
    if (in_range(3, 3) != 1) { bad += 1; }
    return bad;
}
