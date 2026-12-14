// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/fp16-v84.c
// tags: sema aarch64 neon
// review: ok
// c-note: upstream is -fsyntax-only -verify (aarch64 +neon +v8.4a):
// vfmlal/vfmlsl lane[_q] low/high intrinsics take a lane immediate that
// must be in 0..=3 (x4 lane source) or 0..=7 (x8 lane source); -1/4 and
// -1/8 are expected-errors (32 of 64 calls). SafeC has no NEON
// intrinsics, no <arm_neon.h>, no float32x2/4 or float16x4/8 vector
// types, so following ok_arm-mve-immediates.sc every typedef is an i32
// alias and each intrinsic is a plain stub fn of the same name/arity
// returning i32 (the lane argument is last, matching C). The upstream
// errors cannot be reproduced (a stub accepts any i32), so the ok_ file
// is well formed while keeping the shape: every call keeps its literal
// lane (-1, 0, 3/7, 4/8) in source order, wrapped in lane_ok(imm, max)
// -> i32 returning 1 when 0 <= imm <= max (max 3 for x4 sources, 7 for
// x8 sources; the stub itself discards it) else 0, summed in main;
// main asserts 32 in-range of 64. test_fused_multiply_accumulate_f16
// keeps its name/params (vectors become i32 descriptors). main is
// added (C has none). Dimensions folded: vfmlal/vfmlsl (2) x
// lane_low/lane_high x lane/laneq x non-q/q accumulator = 16 groups,
// each 2 in-range + 2 out-of-range pairs; 64 calls total.
type float32x2_t = i32;
type float32x4_t = i32;
type float16x4_t = i32;
type float16x8_t = i32;

fn lane_ok(imm: i32, mx: i32) -> i32 {
    if (imm >= 0) {
        if (imm <= mx) { return 1; }
    }
    return 0;
}

fn cnt_ok(imm: i32) -> i32 {
    if (imm >= 1) {
        if (imm <= 16) { return 1; }
    }
    return 0;
}

fn vfmlal_lane_high_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlal_lane_low_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlal_laneq_high_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlal_laneq_low_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlalq_lane_high_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlalq_lane_low_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlalq_laneq_high_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlalq_laneq_low_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlsl_lane_high_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlsl_lane_low_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlsl_laneq_high_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlsl_laneq_low_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlslq_lane_high_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlslq_lane_low_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlslq_laneq_high_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmlslq_laneq_low_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }

fn test_fused_multiply_accumulate_f16(arg_f32x2: float32x2_t, arg_f32x4: float32x4_t, arg_f16x4: float16x4_t, arg_f16x8: float16x8_t) -> i32 {
    var n: i32 = 0;
    n += vfmlal_lane_low_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(0, 3));
    n += vfmlal_lane_low_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(3, 3));
    n += vfmlal_lane_low_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(-1, 3));
    n += vfmlal_lane_low_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(4, 3));
    n += vfmlal_laneq_low_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(0, 7));
    n += vfmlal_laneq_low_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(7, 7));
    n += vfmlal_laneq_low_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(-1, 7));
    n += vfmlal_laneq_low_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(8, 7));
    n += vfmlalq_lane_low_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(0, 3));
    n += vfmlalq_lane_low_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(3, 3));
    n += vfmlalq_lane_low_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(-1, 3));
    n += vfmlalq_lane_low_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(4, 3));
    n += vfmlalq_laneq_low_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(0, 7));
    n += vfmlalq_laneq_low_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(7, 7));
    n += vfmlalq_laneq_low_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(-1, 7));
    n += vfmlalq_laneq_low_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(8, 7));
    n += vfmlsl_lane_low_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(0, 3));
    n += vfmlsl_lane_low_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(3, 3));
    n += vfmlsl_lane_low_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(-1, 3));
    n += vfmlsl_lane_low_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(4, 3));
    n += vfmlsl_laneq_low_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(0, 7));
    n += vfmlsl_laneq_low_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(7, 7));
    n += vfmlsl_laneq_low_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(-1, 7));
    n += vfmlsl_laneq_low_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(8, 7));
    n += vfmlslq_lane_low_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(0, 3));
    n += vfmlslq_lane_low_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(3, 3));
    n += vfmlslq_lane_low_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(-1, 3));
    n += vfmlslq_lane_low_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(4, 3));
    n += vfmlslq_laneq_low_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(0, 7));
    n += vfmlslq_laneq_low_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(7, 7));
    n += vfmlslq_laneq_low_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(-1, 7));
    n += vfmlslq_laneq_low_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(8, 7));
    n += vfmlal_lane_high_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(0, 3));
    n += vfmlal_lane_high_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(3, 3));
    n += vfmlal_lane_high_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(-1, 3));
    n += vfmlal_lane_high_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(4, 3));
    n += vfmlsl_lane_high_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(0, 3));
    n += vfmlsl_lane_high_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(3, 3));
    n += vfmlsl_lane_high_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(-1, 3));
    n += vfmlsl_lane_high_f16(arg_f32x2, arg_f16x4, arg_f16x4, lane_ok(4, 3));
    n += vfmlalq_lane_high_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(0, 3));
    n += vfmlalq_lane_high_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(3, 3));
    n += vfmlalq_lane_high_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(-1, 3));
    n += vfmlalq_lane_high_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(4, 3));
    n += vfmlslq_lane_high_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(0, 3));
    n += vfmlslq_lane_high_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(3, 3));
    n += vfmlslq_lane_high_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(-1, 3));
    n += vfmlslq_lane_high_f16(arg_f32x4, arg_f16x8, arg_f16x4, lane_ok(4, 3));
    n += vfmlal_laneq_high_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(0, 7));
    n += vfmlal_laneq_high_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(7, 7));
    n += vfmlal_laneq_high_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(-1, 7));
    n += vfmlal_laneq_high_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(8, 7));
    n += vfmlsl_laneq_high_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(0, 7));
    n += vfmlsl_laneq_high_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(7, 7));
    n += vfmlsl_laneq_high_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(-1, 7));
    n += vfmlsl_laneq_high_f16(arg_f32x2, arg_f16x4, arg_f16x8, lane_ok(8, 7));
    n += vfmlalq_laneq_high_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(0, 7));
    n += vfmlalq_laneq_high_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(7, 7));
    n += vfmlalq_laneq_high_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(-1, 7));
    n += vfmlalq_laneq_high_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(8, 7));
    n += vfmlslq_laneq_high_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(0, 7));
    n += vfmlslq_laneq_high_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(7, 7));
    n += vfmlslq_laneq_high_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(-1, 7));
    n += vfmlslq_laneq_high_f16(arg_f32x4, arg_f16x8, arg_f16x8, lane_ok(8, 7));
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_fused_multiply_accumulate_f16(0, 0, 0, 0) != 32) { bad += 1; }
    return bad;
}
