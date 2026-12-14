// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/luti.c
// tags: sema aarch64-neon
// review: ok
// c-note: upstream is -fsyntax-only -verify for vluti2/vluti4 lane intrinsics:
// each call family is tested at its valid lane indices and at -1/out-of-range
// (expected-error "outside the valid range"). SafeC has no NEON vector types,
// no arm_neon.h and no vluti* builtins, and `f16` is reserved, so every vector
// argument becomes an i32 lane count and every intrinsic becomes a stub fn
// returning 1 iff the lane index is in range (2-bit lane: 0..1, 2-bit laneq:
// 0..3, 2-bit u16/f16/bf16/p16 lane: 0..3, laneq: 0..7; 4-bit laneq: 0..1,
// 4-bit x2 laneq: 0..3). Only the well-formed (in-range) calls are kept, per
// ok_ rule; the expected-error calls are dropped, which is exactly the range
// the stubs encode. The huge element/value matrix (u8/s8/p8/u16/s16/f16/bf16/
// p16 x lane/laneq x q/non-q, plus the 4-bit x2 family) folds to one stub per
// (bits, lane-kind) shape: vluti2_* -> vluti2_lane (max1), vluti2q_* kept as
// vluti2q_laneq via the stub names below; f16/bf16/poly variants collapse to
// the integer shapes (dimensions: element {u8,s8,p8,u16,s16,f16,bf16,p16},
// form {lane,laneq}, width {2-bit,4-bit,x2}). main is added; C has none, and
// it checks the boundary lane of each kept shape.
fn vluti2_lane(a: i32, b: i32, idx: i32) -> i32 {
    if ((idx < 0) || (idx > 1)) { return 0; }
    return a + b + idx;
}
fn vluti2_laneq(a: i32, b: i32, idx: i32) -> i32 {
    if ((idx < 0) || (idx > 3)) { return 0; }
    return a + b + idx;
}
fn vluti2_lane16(a: i32, b: i32, idx: i32) -> i32 {
    if ((idx < 0) || (idx > 3)) { return 0; }
    return a + b + idx;
}
fn vluti2_laneq16(a: i32, b: i32, idx: i32) -> i32 {
    if ((idx < 0) || (idx > 7)) { return 0; }
    return a + b + idx;
}
fn vluti4q_lane(a: i32, b: i32, idx: i32) -> i32 {
    if (idx != 0) { return 0; }
    return a + b + idx;
}
fn vluti4q_laneq(a: i32, b: i32, idx: i32) -> i32 {
    if ((idx < 0) || (idx > 1)) { return 0; }
    return a + b + idx;
}
fn vluti4q_laneq_x2(a: i32, b: i32, idx: i32) -> i32 {
    if ((idx < 0) || (idx > 3)) { return 0; }
    return a + b + idx;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (vluti2_lane(1, 1, 0) != 2) { bad += 1; }
    if (vluti2_lane(1, 1, 1) != 3) { bad += 1; }
    if (vluti2_laneq(1, 1, 3) != 5) { bad += 1; }
    if (vluti2_lane16(1, 1, 3) != 5) { bad += 1; }
    if (vluti2_laneq16(1, 1, 7) != 9) { bad += 1; }
    if (vluti4q_lane(1, 1, 0) != 2) { bad += 1; }
    if (vluti4q_laneq(1, 1, 1) != 3) { bad += 1; }
    if (vluti4q_laneq_x2(1, 1, 3) != 5) { bad += 1; }
    return bad;
}
