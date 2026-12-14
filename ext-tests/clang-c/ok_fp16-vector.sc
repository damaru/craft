// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/fp16-vector.c
// tags: sema aarch64 neon
// review: ok
// c-note: upstream is -fsyntax-only -verify (aarch64 +neon +v8.2a):
// vmul/vmulx/vfma/vfms lane[_q] intrinsics (incl. scalar
// vmulh/vmulxh/vfmah/vfmsh forms) take a lane immediate in 0..=3 (x4)
// or 0..=7 (x8) with -1/4, -1/8 expected-errors; vcvt[_q]_n_*
// conversions take a count in 1..16 with 0/17 expected-errors. SafeC
// has no NEON intrinsics, no <arm_neon.h>/<arm_fp16.h>, no
// float16/float16x4/x8 or int16x4/x8 vector types, so following
// ok_arm-mve-immediates.sc every typedef is an i32 alias and each
// intrinsic is a plain stub fn of the same name/arity returning i32
// (lane/count is last, matching C). The upstream errors cannot be
// reproduced (a stub accepts any i32), so the ok_ file is well formed
// while keeping the shape: every call keeps its literal lane/count in
// source order, wrapped in lane_ok(imm, max) (max 3/7) or cnt_ok(imm)
// (1..16) -> i32 returning 1 iff in range else 0 (the stub discards
// it), summed per test fn; main asserts each fn's in-range count
// (62 of 124). test_* fns keep names/params (vectors/scalars become
// i32 descriptors). main is added (C has none). Dimensions folded:
// mul/mulx/fma/fms groups (4 fns, lane/laneq x non-q/q x scalar forms)
// plus s16/u16/f16 conversion groups (3 fns, 1..16 counts).
type float16_t = i32;
type float16x8_t = i32;
type float16x4_t = i32;
type int16x8_t = i32;
type int16x4_t = i32;
type uint16x8_t = i32;
type uint16x4_t = i32;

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

fn vcvt_n_f16_s16(a0: i32, a1: i32) -> i32 { var li: i32 = a1; return li; }
fn vcvt_n_f16_u16(a0: i32, a1: i32) -> i32 { var li: i32 = a1; return li; }
fn vcvt_n_s16_f16(a0: i32, a1: i32) -> i32 { var li: i32 = a1; return li; }
fn vcvt_n_u16_f16(a0: i32, a1: i32) -> i32 { var li: i32 = a1; return li; }
fn vcvtq_n_f16_s16(a0: i32, a1: i32) -> i32 { var li: i32 = a1; return li; }
fn vcvtq_n_s16_f16(a0: i32, a1: i32) -> i32 { var li: i32 = a1; return li; }
fn vcvtq_n_u16_f16(a0: i32, a1: i32) -> i32 { var li: i32 = a1; return li; }
fn vfma_lane_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfma_laneq_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmah_lane_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmah_laneq_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmaq_lane_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmaq_laneq_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfms_lane_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfms_laneq_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmsh_lane_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmsh_laneq_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmsq_lane_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vfmsq_laneq_f16(a0: i32, a1: i32, a2: i32, a3: i32) -> i32 { var li: i32 = a3; return li; }
fn vmul_lane_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmul_laneq_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmulh_lane_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmulh_laneq_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmulq_lane_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmulq_laneq_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmulx_lane_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmulx_laneq_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmulxh_lane_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmulxh_laneq_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmulxq_lane_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }
fn vmulxq_laneq_f16(a0: i32, a1: i32, a2: i32) -> i32 { var li: i32 = a2; return li; }

fn test_multiplication_f16(arg_f16: float16_t, arg_f16x8: float16x8_t, arg_f16x4: float16x4_t) -> i32 {
    var n: i32 = 0;
    n += vmul_lane_f16(arg_f16x4, arg_f16x4, lane_ok(0, 3));
    n += vmul_lane_f16(arg_f16x4, arg_f16x4, lane_ok(3, 3));
    n += vmul_lane_f16(arg_f16x4, arg_f16x4, lane_ok(-1, 3));
    n += vmul_lane_f16(arg_f16x4, arg_f16x4, lane_ok(4, 3));
    n += vmulq_lane_f16(arg_f16x8, arg_f16x4, lane_ok(0, 3));
    n += vmulq_lane_f16(arg_f16x8, arg_f16x4, lane_ok(3, 3));
    n += vmulq_lane_f16(arg_f16x8, arg_f16x4, lane_ok(-1, 3));
    n += vmulq_lane_f16(arg_f16x8, arg_f16x4, lane_ok(4, 3));
    n += vmul_laneq_f16(arg_f16x4, arg_f16x8, lane_ok(0, 7));
    n += vmul_laneq_f16(arg_f16x4, arg_f16x8, lane_ok(7, 7));
    n += vmul_laneq_f16(arg_f16x4, arg_f16x8, lane_ok(-1, 7));
    n += vmul_laneq_f16(arg_f16x4, arg_f16x8, lane_ok(8, 7));
    n += vmulq_laneq_f16(arg_f16x8, arg_f16x8, lane_ok(0, 7));
    n += vmulq_laneq_f16(arg_f16x8, arg_f16x8, lane_ok(7, 7));
    n += vmulq_laneq_f16(arg_f16x8, arg_f16x8, lane_ok(-1, 7));
    n += vmulq_laneq_f16(arg_f16x8, arg_f16x8, lane_ok(8, 7));
    n += vmulh_lane_f16(arg_f16, arg_f16x4, lane_ok(0, 3));
    n += vmulh_lane_f16(arg_f16, arg_f16x4, lane_ok(3, 3));
    n += vmulh_lane_f16(arg_f16, arg_f16x4, lane_ok(-1, 3));
    n += vmulh_lane_f16(arg_f16, arg_f16x4, lane_ok(4, 3));
    n += vmulh_laneq_f16(arg_f16, arg_f16x8, lane_ok(0, 7));
    n += vmulh_laneq_f16(arg_f16, arg_f16x8, lane_ok(7, 7));
    n += vmulh_laneq_f16(arg_f16, arg_f16x8, lane_ok(-1, 7));
    n += vmulh_laneq_f16(arg_f16, arg_f16x8, lane_ok(8, 7));
    return n;
}

fn test_multiply_extended_f16(arg_f16: float16_t, arg_f16x8: float16x8_t, arg_f16x4: float16x4_t) -> i32 {
    var n: i32 = 0;
    n += vmulx_lane_f16(arg_f16x4, arg_f16x4, lane_ok(0, 3));
    n += vmulx_lane_f16(arg_f16x4, arg_f16x4, lane_ok(3, 3));
    n += vmulx_lane_f16(arg_f16x4, arg_f16x4, lane_ok(-1, 3));
    n += vmulx_lane_f16(arg_f16x4, arg_f16x4, lane_ok(4, 3));
    n += vmulxq_lane_f16(arg_f16x8, arg_f16x4, lane_ok(0, 3));
    n += vmulxq_lane_f16(arg_f16x8, arg_f16x4, lane_ok(3, 3));
    n += vmulxq_lane_f16(arg_f16x8, arg_f16x4, lane_ok(-1, 3));
    n += vmulxq_lane_f16(arg_f16x8, arg_f16x4, lane_ok(4, 3));
    n += vmulx_laneq_f16(arg_f16x4, arg_f16x8, lane_ok(0, 7));
    n += vmulx_laneq_f16(arg_f16x4, arg_f16x8, lane_ok(7, 7));
    n += vmulx_laneq_f16(arg_f16x4, arg_f16x8, lane_ok(-1, 7));
    n += vmulx_laneq_f16(arg_f16x4, arg_f16x8, lane_ok(8, 7));
    n += vmulxq_laneq_f16(arg_f16x8, arg_f16x8, lane_ok(0, 7));
    n += vmulxq_laneq_f16(arg_f16x8, arg_f16x8, lane_ok(7, 7));
    n += vmulxq_laneq_f16(arg_f16x8, arg_f16x8, lane_ok(-1, 7));
    n += vmulxq_laneq_f16(arg_f16x8, arg_f16x8, lane_ok(8, 7));
    n += vmulxh_lane_f16(arg_f16, arg_f16x4, lane_ok(0, 3));
    n += vmulxh_lane_f16(arg_f16, arg_f16x4, lane_ok(3, 3));
    n += vmulxh_lane_f16(arg_f16, arg_f16x4, lane_ok(-1, 3));
    n += vmulxh_lane_f16(arg_f16, arg_f16x4, lane_ok(4, 3));
    n += vmulxh_laneq_f16(arg_f16, arg_f16x8, lane_ok(0, 7));
    n += vmulxh_laneq_f16(arg_f16, arg_f16x8, lane_ok(7, 7));
    n += vmulxh_laneq_f16(arg_f16, arg_f16x8, lane_ok(-1, 7));
    n += vmulxh_laneq_f16(arg_f16, arg_f16x8, lane_ok(8, 7));
    return n;
}

fn test_fused_multiply_accumulate_f16(arg_f16: float16_t, arg_f16x8: float16x8_t, arg_f16x4: float16x4_t) -> i32 {
    var n: i32 = 0;
    n += vfma_lane_f16(arg_f16x4, arg_f16x4, arg_f16x4, lane_ok(0, 3));
    n += vfma_lane_f16(arg_f16x4, arg_f16x4, arg_f16x4, lane_ok(3, 3));
    n += vfma_lane_f16(arg_f16x4, arg_f16x4, arg_f16x4, lane_ok(-1, 3));
    n += vfma_lane_f16(arg_f16x4, arg_f16x4, arg_f16x4, lane_ok(4, 3));
    n += vfmaq_lane_f16(arg_f16x8, arg_f16x8, arg_f16x4, lane_ok(0, 3));
    n += vfmaq_lane_f16(arg_f16x8, arg_f16x8, arg_f16x4, lane_ok(3, 3));
    n += vfmaq_lane_f16(arg_f16x8, arg_f16x8, arg_f16x4, lane_ok(-1, 3));
    n += vfmaq_lane_f16(arg_f16x8, arg_f16x8, arg_f16x4, lane_ok(4, 3));
    n += vfma_laneq_f16(arg_f16x4, arg_f16x4, arg_f16x8, lane_ok(0, 7));
    n += vfma_laneq_f16(arg_f16x4, arg_f16x4, arg_f16x8, lane_ok(7, 7));
    n += vfma_laneq_f16(arg_f16x4, arg_f16x4, arg_f16x8, lane_ok(-1, 7));
    n += vfma_laneq_f16(arg_f16x4, arg_f16x4, arg_f16x8, lane_ok(8, 7));
    n += vfmaq_laneq_f16(arg_f16x8, arg_f16x8, arg_f16x8, lane_ok(0, 7));
    n += vfmaq_laneq_f16(arg_f16x8, arg_f16x8, arg_f16x8, lane_ok(7, 7));
    n += vfmaq_laneq_f16(arg_f16x8, arg_f16x8, arg_f16x8, lane_ok(-1, 7));
    n += vfmaq_laneq_f16(arg_f16x8, arg_f16x8, arg_f16x8, lane_ok(8, 7));
    n += vfmah_lane_f16(arg_f16, arg_f16, arg_f16x4, lane_ok(0, 3));
    n += vfmah_lane_f16(arg_f16, arg_f16, arg_f16x4, lane_ok(3, 3));
    n += vfmah_lane_f16(arg_f16, arg_f16, arg_f16x4, lane_ok(-1, 3));
    n += vfmah_lane_f16(arg_f16, arg_f16, arg_f16x4, lane_ok(4, 3));
    n += vfmah_laneq_f16(arg_f16, arg_f16, arg_f16x8, lane_ok(0, 7));
    n += vfmah_laneq_f16(arg_f16, arg_f16, arg_f16x8, lane_ok(7, 7));
    n += vfmah_laneq_f16(arg_f16, arg_f16, arg_f16x8, lane_ok(-1, 7));
    n += vfmah_laneq_f16(arg_f16, arg_f16, arg_f16x8, lane_ok(8, 7));
    n += vfms_lane_f16(arg_f16x4, arg_f16x4, arg_f16x4, lane_ok(0, 3));
    n += vfms_lane_f16(arg_f16x4, arg_f16x4, arg_f16x4, lane_ok(3, 3));
    n += vfms_lane_f16(arg_f16x4, arg_f16x4, arg_f16x4, lane_ok(-1, 3));
    n += vfms_lane_f16(arg_f16x4, arg_f16x4, arg_f16x4, lane_ok(4, 3));
    n += vfmsq_lane_f16(arg_f16x8, arg_f16x8, arg_f16x4, lane_ok(0, 3));
    n += vfmsq_lane_f16(arg_f16x8, arg_f16x8, arg_f16x4, lane_ok(3, 3));
    n += vfmsq_lane_f16(arg_f16x8, arg_f16x8, arg_f16x4, lane_ok(-1, 3));
    n += vfmsq_lane_f16(arg_f16x8, arg_f16x8, arg_f16x4, lane_ok(4, 3));
    n += vfms_laneq_f16(arg_f16x4, arg_f16x4, arg_f16x8, lane_ok(0, 7));
    n += vfms_laneq_f16(arg_f16x4, arg_f16x4, arg_f16x8, lane_ok(7, 7));
    n += vfms_laneq_f16(arg_f16x4, arg_f16x4, arg_f16x8, lane_ok(-1, 7));
    n += vfms_laneq_f16(arg_f16x4, arg_f16x4, arg_f16x8, lane_ok(8, 7));
    n += vfmsq_laneq_f16(arg_f16x8, arg_f16x8, arg_f16x8, lane_ok(0, 7));
    n += vfmsq_laneq_f16(arg_f16x8, arg_f16x8, arg_f16x8, lane_ok(7, 7));
    n += vfmsq_laneq_f16(arg_f16x8, arg_f16x8, arg_f16x8, lane_ok(-1, 7));
    n += vfmsq_laneq_f16(arg_f16x8, arg_f16x8, arg_f16x8, lane_ok(8, 7));
    n += vfmsh_lane_f16(arg_f16, arg_f16, arg_f16x4, lane_ok(0, 3));
    n += vfmsh_lane_f16(arg_f16, arg_f16, arg_f16x4, lane_ok(3, 3));
    n += vfmsh_lane_f16(arg_f16, arg_f16, arg_f16x4, lane_ok(-1, 3));
    n += vfmsh_lane_f16(arg_f16, arg_f16, arg_f16x4, lane_ok(4, 3));
    n += vfmsh_laneq_f16(arg_f16, arg_f16, arg_f16x8, lane_ok(0, 7));
    n += vfmsh_laneq_f16(arg_f16, arg_f16, arg_f16x8, lane_ok(7, 7));
    n += vfmsh_laneq_f16(arg_f16, arg_f16, arg_f16x8, lane_ok(-1, 7));
    n += vfmsh_laneq_f16(arg_f16, arg_f16, arg_f16x8, lane_ok(8, 7));
    return n;
}

fn test_conversions_s16(arg_i16x8: int16x8_t, arg_i16x4: int16x4_t) -> i32 {
    var n: i32 = 0;
    n += vcvt_n_f16_s16(arg_i16x4, cnt_ok(1));
    n += vcvt_n_f16_s16(arg_i16x4, cnt_ok(16));
    n += vcvt_n_f16_s16(arg_i16x4, cnt_ok(0));
    n += vcvt_n_f16_s16(arg_i16x4, cnt_ok(17));
    n += vcvtq_n_f16_s16(arg_i16x8, cnt_ok(1));
    n += vcvtq_n_f16_s16(arg_i16x8, cnt_ok(16));
    n += vcvtq_n_f16_s16(arg_i16x8, cnt_ok(0));
    n += vcvtq_n_f16_s16(arg_i16x8, cnt_ok(17));
    return n;
}

fn test_conversions_u16(arg_u16x8: uint16x8_t, arg_u16x4: uint16x4_t) -> i32 {
    var n: i32 = 0;
    n += vcvt_n_f16_u16(arg_u16x4, cnt_ok(1));
    n += vcvt_n_f16_u16(arg_u16x4, cnt_ok(16));
    n += vcvt_n_f16_u16(arg_u16x4, cnt_ok(0));
    n += vcvt_n_f16_u16(arg_u16x4, cnt_ok(17));
    return n;
}

fn test_conversions_f16(arg_f16x8: float16x8_t, arg_f16x4: float16x4_t) -> i32 {
    var n: i32 = 0;
    n += vcvt_n_s16_f16(arg_f16x4, cnt_ok(1));
    n += vcvt_n_s16_f16(arg_f16x4, cnt_ok(16));
    n += vcvt_n_s16_f16(arg_f16x4, cnt_ok(0));
    n += vcvt_n_s16_f16(arg_f16x4, cnt_ok(17));
    n += vcvtq_n_s16_f16(arg_f16x8, cnt_ok(1));
    n += vcvtq_n_s16_f16(arg_f16x8, cnt_ok(16));
    n += vcvtq_n_s16_f16(arg_f16x8, cnt_ok(0));
    n += vcvtq_n_s16_f16(arg_f16x8, cnt_ok(17));
    n += vcvt_n_u16_f16(arg_f16x4, cnt_ok(1));
    n += vcvt_n_u16_f16(arg_f16x4, cnt_ok(16));
    n += vcvt_n_u16_f16(arg_f16x4, cnt_ok(0));
    n += vcvt_n_u16_f16(arg_f16x4, cnt_ok(17));
    n += vcvtq_n_u16_f16(arg_f16x8, cnt_ok(1));
    n += vcvtq_n_u16_f16(arg_f16x8, cnt_ok(16));
    n += vcvtq_n_u16_f16(arg_f16x8, cnt_ok(0));
    n += vcvtq_n_u16_f16(arg_f16x8, cnt_ok(17));
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_multiplication_f16(0, 0, 0) != 12) { bad += 1; }
    if (test_multiply_extended_f16(0, 0, 0) != 12) { bad += 1; }
    if (test_fused_multiply_accumulate_f16(0, 0, 0) != 24) { bad += 1; }
    if (test_conversions_s16(0, 0) != 4) { bad += 1; }
    if (test_conversions_u16(0, 0) != 2) { bad += 1; }
    if (test_conversions_f16(0, 0) != 8) { bad += 1; }
    return bad;
}
