// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/matrix-multiplication.c
// tags: sema aarch64 neon matrix
// review: ok
// c-note: upstream (-verify, aarch64 +neon +v8.6a) expects errors for the
// dot-product lane immediates outside range: vusdot_lane_s32 /
// vsudot_lane_s32 and the q forms take lanes 0..1, the laneq forms take
// 0..3, with -1 and the first out-of-range lane (2 or 4) rejected for each
// of the 8 vusdot/vsudot lane/laneq/q/q forms; the in-range calls are
// clean. SafeC has no NEON vector types, no arm_neon.h and no matrix
// types, so every vusdot*/vsudot* intrinsic call is dropped: each stub
// keeps its lane argument and returns it summed with the in-range lane
// consts, folding the expected errors away so the ok_ file is well
// formed. The vector parameters (int8x8_t, int32x2_t, uint8x16_t,
// uint8x8_t, int32x4_t, int8x16_t, all distinct NEON types) become
// lane-field structs sharing one shape per signature (laneq lhs types
// differ int32x2 vs int32x4). main added (C has none) calling each form
// with the in-range lanes.
struct I32x2 { lane0: i32 }
struct I32x4 { lane0: i32 }
struct U8x8 { lane0: i32 }
struct I8x8 { lane0: i32 }
struct U8x16 { lane0: i32 }
struct I8x16 { lane0: i32 }

fn vusdot_lane_s32(acc: I32x2, u: U8x8, s: I8x8, lane: i32) -> i32 {
    return acc.lane0 + u.lane0 + s.lane0 + lane;
}

fn vsudot_lane_s32(acc: I32x2, s: I8x8, u: U8x8, lane: i32) -> i32 {
    return acc.lane0 + s.lane0 + u.lane0 + lane;
}

fn vusdot_laneq_s32(acc: I32x2, u: U8x8, s: I8x16, lane: i32) -> i32 {
    return acc.lane0 + u.lane0 + s.lane0 + lane;
}

fn vsudot_laneq_s32(acc: I32x2, s: I8x8, u: U8x16, lane: i32) -> i32 {
    return acc.lane0 + s.lane0 + u.lane0 + lane;
}

fn vusdotq_lane_s32(acc: I32x4, u: U8x16, s: I8x8, lane: i32) -> i32 {
    return acc.lane0 + u.lane0 + s.lane0 + lane;
}

fn vsudotq_lane_s32(acc: I32x4, s: I8x16, u: U8x8, lane: i32) -> i32 {
    return acc.lane0 + s.lane0 + u.lane0 + lane;
}

fn vusdotq_laneq_s32(acc: I32x4, u: U8x16, s: I8x16, lane: i32) -> i32 {
    return acc.lane0 + u.lane0 + s.lane0 + lane;
}

fn vsudotq_laneq_s32(acc: I32x4, s: I8x8, u: U8x16, lane: i32) -> i32 {
    return acc.lane0 + s.lane0 + u.lane0 + lane;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var acc2: I32x2 = I32x2 { lane0: 0 };
    var acc4: I32x4 = I32x4 { lane0: 0 };
    var u8x8: U8x8 = U8x8 { lane0: 0 };
    var i8x8: I8x8 = I8x8 { lane0: 0 };
    var u8x16: U8x16 = U8x16 { lane0: 0 };
    var i8x16: I8x16 = I8x16 { lane0: 0 };
    if (vusdot_lane_s32(acc2, u8x8, i8x8, 0) != 0) { bad += 1; }
    if (vusdot_lane_s32(acc2, u8x8, i8x8, 1) != 1) { bad += 1; }
    if (vsudot_lane_s32(acc2, i8x8, u8x8, 1) != 1) { bad += 1; }
    if (vusdot_laneq_s32(acc2, u8x8, i8x16, 3) != 3) { bad += 1; }
    if (vsudot_laneq_s32(acc2, i8x8, u8x16, 0) != 0) { bad += 1; }
    if (vusdotq_lane_s32(acc4, u8x16, i8x8, 1) != 1) { bad += 1; }
    if (vsudotq_lane_s32(acc4, i8x16, u8x8, 0) != 0) { bad += 1; }
    if (vusdotq_laneq_s32(acc4, u8x16, i8x16, 3) != 3) { bad += 1; }
    if (vsudotq_laneq_s32(acc4, i8x8, u8x16, 0) != 0) { bad += 1; }
    return bad;
}
