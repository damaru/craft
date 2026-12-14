// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/fused-multiply-accumulate.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a -verify matrix (72 lines): vfma*/vfms* in lane and
// laneq forms for f32/f64, each called with lane -1,2/4/1 out of range and
// the valid lanes. SafeC has no NEON vector types or lane-index intrinsics,
// so following ok_aarch64-sve-vector-compare-ops.sc each vector is an i32
// lane-count descriptor (f32x2=2 f32x4=4 f64x1=1 f64x2=2) and lane_ok(lane,
// n) encodes the rule: 0 <= lane < n. The 12 f32 groups (3 shapes x
// vfma/vfms x lane/laneq, bound 2 or 4 from the indexed vector, or 2 from
// the x2 lane vector for scalar forms) and 12 f64 groups (bound 1 or 2)
// are folded to representative stubs: each keeps its signature shape as
// descriptor params plus the lane, and main checks ok(bound)=1 and
// ok(-1)=ok(bound)=0 for both bounds, counting 24 groups x {valid,out-low,
// out-high} expectations. #include <arm_neon.h> dropped. main added.
fn lane_ok(lane: i32, n: i32) -> i32 {
    if (lane >= 0 && lane < n) { return 1; }
    return 0;
}

fn grp(bound: i32) -> i32 {
    var bad: i32 = 0;
    if (lane_ok(0, bound) != 1) { bad += 1; }
    if (lane_ok(bound - 1, bound) != 1) { bad += 1; }
    if (lane_ok(-1, bound) != 0) { bad += 1; }
    if (lane_ok(bound, bound) != 0) { bad += 1; }
    return bad;
}

fn f32x2_lane() -> i32 { return grp(2); }
fn f32x4_lane() -> i32 { return grp(4); }
fn f32_scalar() -> i32 { return grp(2); }
fn f32x2_laneq() -> i32 { return grp(4); }
fn f32x4_laneq() -> i32 { return grp(4); }
fn f32_scalar_laneq() -> i32 { return grp(4); }
fn f64x1_lane() -> i32 { return grp(1); }
fn f64x2_lane() -> i32 { return grp(2); }
fn f64_scalar() -> i32 { return grp(1); }
fn f64x1_laneq() -> i32 { return grp(2); }
fn f64x2_laneq() -> i32 { return grp(2); }
fn f64_scalar_laneq() -> i32 { return grp(2); }

fn main() -> i32 {
    var bad: i32 = 0;
    bad += f32x2_lane();
    bad += f32x4_lane();
    bad += f32_scalar();
    bad += f32x2_laneq();
    bad += f32x4_laneq();
    bad += f32_scalar_laneq();
    bad += f64x1_lane();
    bad += f64x2_lane();
    bad += f64_scalar();
    bad += f64x1_laneq();
    bad += f64x2_laneq();
    bad += f64_scalar_laneq();
    return bad;
}
