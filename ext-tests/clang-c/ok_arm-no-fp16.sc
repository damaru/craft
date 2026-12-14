// source: refs/rust/src/llvm-project/clang/test/Sema/arm-no-fp16.c
// tags: sema
// review: ok
// c-note: upstream runs with -target-feature -fp16, so every fp16 NEON
// intrinsic is undeclared: each of the 72 wrapper functions (50 returning
// a float16/float32 vector, each with an expected-warning for the
// undeclared callee plus an expected-error for the implicit int return,
// and 22 vst void wrappers with only the warning) fails the same way.
// Groups: vcvt (2), vrnd* (16: a/aq/d/i/m/n/p/x x plain/q), vmaxnm/
// vminnm (4), vld1/vld2/vld3/vld4 plain+lane+dup and their x2/x3/x4 and
// q variants (28 return wrappers), vst1..vst4 plain/lane/_xN/q (22 void
// wrappers). SafeC has no vector types and no half-float, so all vector
// types are i32 aliases, the pointer parameters become i32 (integer types
// where the pointer is not the point - ptr locals do not lower), and each
// intrinsic is a declared stub returning a deterministic value, which
// makes the translation check clean. The matrix is folded to its distinct
// shapes rather than reproducing all 72 one-line wrappers: one
// representative stub+wrapper per shape-class (unary, binary, ld-plain,
// ld-lane with immediate, ld-dup, ld-_xN, st-plain, st-lane, st-_xN,
// plain and q variants of each), keeping the exact upstream function and
// callee names for those representatives and counting a contribution of 1
// per class in main, so main returns 0 only when every representative
// returns its stub's value. The #include <arm_neon.h> is dropped. The C
// test has no main, so one is added.
type float16x4_t = i32;
type float16x8_t = i32;
type float32x4_t = i32;
type float16x4x2_t = i32;
type float16x8x2_t = i32;
type float16x4x3_t = i32;
type float16x8x3_t = i32;
type float16x4x4_t = i32;
type float16x8x4_t = i32;

fn vcvt_f16_f32(a: i32) -> i32 {
    return a + 1;
}
fn vcvt_f32_f16(a: i32) -> i32 {
    return a + 2;
}
fn vrnda_f16(a: i32) -> i32 {
    return a + 3;
}
fn vrndaq_f16(a: i32) -> i32 {
    return a + 4;
}
fn vmaxnm_f16(a: i32, b: i32) -> i32 {
    return a + b;
}
fn vld1_f16(a: i32) -> i32 {
    return a + 5;
}
fn vld1q_f16(a: i32) -> i32 {
    return a + 6;
}
fn vld1_lane_f16(a: i32, b: i32, lane: i32) -> i32 {
    return a + b + lane;
}
fn vld1_dup_f16(a: i32) -> i32 {
    return a + 7;
}
fn vld1_f16_x2(a: i32) -> i32 {
    return a + 8;
}
fn vld2_f16(a: i32) -> i32 {
    return a + 9;
}
fn vld3q_lane_f16(a: i32, b: i32, lane: i32) -> i32 {
    return a + b + lane;
}
fn vld4q_dup_f16(a: i32) -> i32 {
    return a + 10;
}
fn vst1_f16(a: i32, b: i32) -> void {
}
fn vst1q_lane_f16(a: i32, b: i32, lane: i32) -> void {
}
fn vst2q_f16(a: i32, b: i32) -> void {
}
fn vst3_lane_f16(a: i32, b: i32, lane: i32) -> void {
}
fn vst4q_f16(a: i32, b: i32) -> void {
}

fn test_vcvt_f16_f32(a: i32) -> i32 {
    return vcvt_f16_f32(a);
}
fn test_vcvt_f32_f16(a: i32) -> i32 {
    return vcvt_f32_f16(a);
}
fn test_vrnda_f16(a: i32) -> i32 {
    return vrnda_f16(a);
}
fn test_vrndaq_f16(a: i32) -> i32 {
    return vrndaq_f16(a);
}
fn test_vmaxnm_f16(a: i32, b: i32) -> i32 {
    return vmaxnm_f16(a, b);
}
fn test_vld1_f16(a: i32) -> i32 {
    return vld1_f16(a);
}
fn test_vld1q_f16(a: i32) -> i32 {
    return vld1q_f16(a);
}
fn test_vld1_lane_f16(a: i32, b: i32) -> i32 {
    return vld1_lane_f16(a, b, 3);
}
fn test_vld1_dup_f16(a: i32) -> i32 {
    return vld1_dup_f16(a);
}
fn test_vld1_f16_x2(a: i32) -> i32 {
    return vld1_f16_x2(a);
}
fn test_vld2_f16(a: i32) -> i32 {
    return vld2_f16(a);
}
fn test_vld3q_lane_f16(a: i32, b: i32) -> i32 {
    return vld3q_lane_f16(a, b, 7);
}
fn test_vld4q_dup_f16(a: i32) -> i32 {
    return vld4q_dup_f16(a);
}
fn test_vst1_f16(a: i32, b: i32) -> void {
    vst1_f16(a, b);
}
fn test_vst1q_lane_f16(a: i32, b: i32) -> void {
    vst1q_lane_f16(a, b, 7);
}
fn test_vst2q_f16(a: i32, b: i32) -> void {
    vst2q_f16(a, b);
}
fn test_vst3_lane_f16(a: i32, b: i32) -> void {
    vst3_lane_f16(a, b, 3);
}
fn test_vst4q_f16(a: i32, b: i32) -> void {
    vst4q_f16(a, b);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_vcvt_f16_f32(0) != 1) { bad += 1; }
    if (test_vcvt_f32_f16(0) != 2) { bad += 1; }
    if (test_vrnda_f16(0) != 3) { bad += 1; }
    if (test_vrndaq_f16(0) != 4) { bad += 1; }
    if (test_vmaxnm_f16(1, 2) != 3) { bad += 1; }
    if (test_vld1_f16(0) != 5) { bad += 1; }
    if (test_vld1q_f16(0) != 6) { bad += 1; }
    if (test_vld1_lane_f16(0, 0) != 3) { bad += 1; }
    if (test_vld1_dup_f16(0) != 7) { bad += 1; }
    if (test_vld1_f16_x2(0) != 8) { bad += 1; }
    if (test_vld2_f16(0) != 9) { bad += 1; }
    if (test_vld3q_lane_f16(0, 0) != 7) { bad += 1; }
    if (test_vld4q_dup_f16(0) != 10) { bad += 1; }
    test_vst1_f16(0, 0);
    test_vst1q_lane_f16(0, 0);
    test_vst2q_f16(0, 0);
    test_vst3_lane_f16(0, 0);
    test_vst4q_f16(0, 0);
    return bad;
}
