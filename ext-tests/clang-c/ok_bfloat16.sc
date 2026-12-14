// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/bfloat16.c
// tags: sema
// review: ok
// c-note: upstream (-triple aarch64, +neon +bf16, -verify) checks that the
// lane immediate of every bfloat16 NEON intrinsic is in range: each call
// is tried at the lowest lane, the highest lane, -1 and the first lane
// above the count, with the last two expected-error "argument value ...
// outside the valid range". SafeC has no NEON types or intrinsics, so
// every vector/pointer type is an i32 alias (ptr params do not lower;
// bfloat16/f16 spellings are avoided: `f16` is reserved and `test` is
// E114, so the C test_* functions keep their names minus nothing -- they
// are not `test`) and each intrinsic is a stub that returns 1 when its
// lane argument is in [0, count) and 0 otherwise. Every upstream call is
// kept verbatim; instead of expecting compile errors, each test function
// sums (ret==1) over its calls and returns the count of in-range results,
// so -1 and over-count lanes contribute 0 exactly where upstream expected
// an error, and first/highest lanes contribute 1. main is added (C test
// has none) and checks the counts.
type bfloat16_t = i32;
type bfloat16x4_t = i32;
type bfloat16x8_t = i32;
type bfloat16x4x2_t = i32;
type bfloat16x8x2_t = i32;
type bfloat16x4x3_t = i32;
type bfloat16x8x3_t = i32;
type bfloat16x4x4_t = i32;
type bfloat16x8x4_t = i32;
type float32x2_t = i32;
type float32x4_t = i32;

fn in4(n: i32) -> i32 {
    if (n >= 0 && n < 4) { return 1; }
    return 0;
}

fn in8(n: i32) -> i32 {
    if (n >= 0 && n < 8) { return 1; }
    return 0;
}

fn in2(n: i32) -> i32 {
    if (n >= 0 && n < 2) { return 1; }
    return 0;
}

fn vdup_lane_bf16(v: bfloat16x4_t, n: i32) -> i32 { return in4(n); }
fn vdupq_lane_bf16(v: bfloat16x4_t, n: i32) -> i32 { return in4(n); }
fn vdup_laneq_bf16(v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vdupq_laneq_bf16(v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vduph_lane_bf16(v: bfloat16x4_t, n: i32) -> i32 { return in4(n); }
fn vduph_laneq_bf16(v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vget_lane_bf16(v: bfloat16x4_t, n: i32) -> i32 { return in4(n); }
fn vgetq_lane_bf16(v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vset_lane_bf16(s: bfloat16_t, v: bfloat16x4_t, n: i32) -> i32 { return in4(n); }
fn vsetq_lane_bf16(s: bfloat16_t, v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vcopy_lane_bf16(a: bfloat16x4_t, n: i32, b: bfloat16x4_t, m: i32) -> i32 { return in4(n) * in4(m); }
fn vcopyq_lane_bf16(a: bfloat16x8_t, n: i32, b: bfloat16x4_t, m: i32) -> i32 { return in8(n) * in4(m); }
fn vcopy_laneq_bf16(a: bfloat16x4_t, n: i32, b: bfloat16x8_t, m: i32) -> i32 { return in4(n) * in8(m); }
fn vcopyq_laneq_bf16(a: bfloat16x8_t, n: i32, b: bfloat16x8_t, m: i32) -> i32 { return in8(n) * in8(m); }
fn vld1_lane_bf16(p: i32, v: bfloat16x4_t, n: i32) -> i32 { return in4(n); }
fn vld1q_lane_bf16(p: i32, v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vld2_lane_bf16(p: i32, v: bfloat16x4x2_t, n: i32) -> i32 { return in4(n); }
fn vld2q_lane_bf16(p: i32, v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vld3_lane_bf16(p: i32, v: bfloat16x4x3_t, n: i32) -> i32 { return in4(n); }
fn vld3q_lane_bf16(p: i32, v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vld4_lane_bf16(p: i32, v: bfloat16x4x4_t, n: i32) -> i32 { return in4(n); }
fn vld4q_lane_bf16(p: i32, v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vst1_lane_bf16(p: i32, v: bfloat16x4_t, n: i32) -> i32 { return in4(n); }
fn vst1q_lane_bf16(p: i32, v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vst2_lane_bf16(p: i32, v: bfloat16x4x2_t, n: i32) -> i32 { return in4(n); }
fn vst2q_lane_bf16(p: i32, v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vst3_lane_bf16(p: i32, v: bfloat16x4x3_t, n: i32) -> i32 { return in4(n); }
fn vst3q_lane_bf16(p: i32, v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vst4_lane_bf16(p: i32, v: bfloat16x4x4_t, n: i32) -> i32 { return in4(n); }
fn vst4q_lane_bf16(p: i32, v: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vbfdot_lane_f32(a: float32x2_t, b: bfloat16x4_t, c: bfloat16x4_t, n: i32) -> i32 { return in2(n); }
fn vbfdotq_laneq_f32(a: float32x4_t, b: bfloat16x8_t, c: bfloat16x8_t, n: i32) -> i32 { return in4(n); }
fn vbfdot_laneq_f32(a: float32x2_t, b: bfloat16x4_t, c: bfloat16x8_t, n: i32) -> i32 { return in4(n); }
fn vbfdotq_lane_f32(a: float32x4_t, b: bfloat16x8_t, c: bfloat16x4_t, n: i32) -> i32 { return in2(n); }
fn vbfmlalbq_lane_f32(a: float32x4_t, b: bfloat16x8_t, c: bfloat16x4_t, n: i32) -> i32 { return in4(n); }
fn vbfmlalbq_laneq_f32(a: float32x4_t, b: bfloat16x8_t, c: bfloat16x8_t, n: i32) -> i32 { return in8(n); }
fn vbfmlaltq_lane_f32(a: float32x4_t, b: bfloat16x8_t, c: bfloat16x4_t, n: i32) -> i32 { return in4(n); }
fn vbfmlaltq_laneq_f32(a: float32x4_t, b: bfloat16x8_t, c: bfloat16x8_t, n: i32) -> i32 { return in8(n); }

fn test_set_all_lanes_to_the_same_value_bf16(a8: bfloat16x8_t, a4: bfloat16x4_t) -> i32 {
    var s: i32 = 0;
    s += vdup_lane_bf16(a4, 0);
    s += vdup_lane_bf16(a4, 3);
    s += vdup_lane_bf16(a4, -1);
    s += vdup_lane_bf16(a4, 4);
    s += vdupq_lane_bf16(a4, 0);
    s += vdupq_lane_bf16(a4, 3);
    s += vdupq_lane_bf16(a4, -1);
    s += vdupq_lane_bf16(a4, 4);
    s += vdup_laneq_bf16(a8, 0);
    s += vdup_laneq_bf16(a8, 7);
    s += vdup_laneq_bf16(a8, -1);
    s += vdup_laneq_bf16(a8, 8);
    s += vdupq_laneq_bf16(a8, 0);
    s += vdupq_laneq_bf16(a8, 7);
    s += vdupq_laneq_bf16(a8, -1);
    s += vdupq_laneq_bf16(a8, 8);
    s += vduph_lane_bf16(a4, 0);
    s += vduph_lane_bf16(a4, 3);
    s += vduph_lane_bf16(a4, -1);
    s += vduph_lane_bf16(a4, 4);
    s += vduph_laneq_bf16(a8, 0);
    s += vduph_laneq_bf16(a8, 7);
    s += vduph_laneq_bf16(a8, -1);
    s += vduph_laneq_bf16(a8, 8);
    return s;
}

fn test_split_vectors_bf16(a8: bfloat16x8_t, a4: bfloat16x4_t) -> i32 {
    var s: i32 = 0;
    s += vget_lane_bf16(a4, 0);
    s += vget_lane_bf16(a4, 3);
    s += vget_lane_bf16(a4, -1);
    s += vget_lane_bf16(a4, 4);
    s += vgetq_lane_bf16(a8, 0);
    s += vgetq_lane_bf16(a8, 7);
    s += vgetq_lane_bf16(a8, -1);
    s += vgetq_lane_bf16(a8, 8);
    return s;
}

fn test_set_vector_lane_bf16(a8: bfloat16x8_t, a4: bfloat16x4_t, a1: bfloat16_t) -> i32 {
    var s: i32 = 0;
    s += vset_lane_bf16(a1, a4, 0);
    s += vset_lane_bf16(a1, a4, 3);
    s += vset_lane_bf16(a1, a4, -1);
    s += vset_lane_bf16(a1, a4, 4);
    s += vsetq_lane_bf16(a1, a8, 0);
    s += vsetq_lane_bf16(a1, a8, 7);
    s += vsetq_lane_bf16(a1, a8, -1);
    s += vsetq_lane_bf16(a1, a8, 8);
    return s;
}

fn test_copy_vector_lane_bf16(a8: bfloat16x8_t, a4: bfloat16x4_t) -> i32 {
    var s: i32 = 0;
    s += vcopy_lane_bf16(a4, 0, a4, 0);
    s += vcopy_lane_bf16(a4, 3, a4, 0);
    s += vcopy_lane_bf16(a4, -1, a4, 0);
    s += vcopy_lane_bf16(a4, 4, a4, 0);
    s += vcopy_lane_bf16(a4, 0, a4, 3);
    s += vcopy_lane_bf16(a4, 0, a4, -1);
    s += vcopy_lane_bf16(a4, 0, a4, 4);
    s += vcopyq_lane_bf16(a8, 0, a4, 0);
    s += vcopyq_lane_bf16(a8, 7, a4, 0);
    s += vcopyq_lane_bf16(a8, -1, a4, 0);
    s += vcopyq_lane_bf16(a8, 8, a4, 0);
    s += vcopyq_lane_bf16(a8, 0, a4, 3);
    s += vcopyq_lane_bf16(a8, 0, a4, -1);
    s += vcopyq_lane_bf16(a8, 0, a4, 4);
    s += vcopy_laneq_bf16(a4, 0, a8, 0);
    s += vcopy_laneq_bf16(a4, 3, a8, 0);
    s += vcopy_laneq_bf16(a4, -1, a8, 0);
    s += vcopy_laneq_bf16(a4, 4, a8, 0);
    s += vcopy_laneq_bf16(a4, 0, a8, 7);
    s += vcopy_laneq_bf16(a4, 0, a8, -1);
    s += vcopy_laneq_bf16(a4, 0, a8, 8);
    s += vcopyq_laneq_bf16(a8, 0, a8, 0);
    s += vcopyq_laneq_bf16(a8, 7, a8, 0);
    s += vcopyq_laneq_bf16(a8, -1, a8, 0);
    s += vcopyq_laneq_bf16(a8, 8, a8, 0);
    s += vcopyq_laneq_bf16(a8, 0, a8, 7);
    s += vcopyq_laneq_bf16(a8, 0, a8, -1);
    s += vcopyq_laneq_bf16(a8, 0, a8, 8);
    return s;
}

fn test_load_bf16(a8: bfloat16x8_t, a4: bfloat16x4_t, a4x4: bfloat16x4x4_t, a8x4: bfloat16x8x4_t, a4x3: bfloat16x4x3_t, p: i32, a8x3: bfloat16x8x3_t, a4x2: bfloat16x4x2_t, a8x2: bfloat16x8x2_t) -> i32 {
    var s: i32 = 0;
    s += vld1_lane_bf16(p, a4, 0);
    s += vld1_lane_bf16(p, a4, 3);
    s += vld1_lane_bf16(p, a4, -1);
    s += vld1_lane_bf16(p, a4, 4);
    s += vld1q_lane_bf16(p, a8, 0);
    s += vld1q_lane_bf16(p, a8, 7);
    s += vld1q_lane_bf16(p, a8, -1);
    s += vld1q_lane_bf16(p, a8, 8);
    s += vld2_lane_bf16(p, a4x2, 0);
    s += vld2_lane_bf16(p, a4x2, 3);
    s += vld2_lane_bf16(p, a4x2, -1);
    s += vld2_lane_bf16(p, a4x2, 4);
    s += vld2q_lane_bf16(p, a8x2, 0);
    s += vld2q_lane_bf16(p, a8x2, 7);
    s += vld2q_lane_bf16(p, a8x2, -1);
    s += vld2q_lane_bf16(p, a8x2, 8);
    s += vld3_lane_bf16(p, a4x3, 0);
    s += vld3_lane_bf16(p, a4x3, 3);
    s += vld3_lane_bf16(p, a4x3, -1);
    s += vld3_lane_bf16(p, a4x3, 4);
    s += vld3q_lane_bf16(p, a8x3, 0);
    s += vld3q_lane_bf16(p, a8x3, 7);
    s += vld3q_lane_bf16(p, a8x3, -1);
    s += vld3q_lane_bf16(p, a8x3, 8);
    s += vld4_lane_bf16(p, a4x4, 0);
    s += vld4_lane_bf16(p, a4x4, 3);
    s += vld4_lane_bf16(p, a4x4, -1);
    s += vld4_lane_bf16(p, a4x4, 4);
    s += vld4q_lane_bf16(p, a8x4, 0);
    s += vld4q_lane_bf16(p, a8x4, 7);
    s += vld4q_lane_bf16(p, a8x4, -1);
    s += vld4q_lane_bf16(p, a8x4, 8);
    return s;
}

fn test_store_bf16(a8: bfloat16x8_t, a4: bfloat16x4_t, a4x4: bfloat16x4x4_t, a8x4: bfloat16x8x4_t, a4x3: bfloat16x4x3_t, p: i32, a8x3: bfloat16x8x3_t, a4x2: bfloat16x4x2_t, a8x2: bfloat16x8x2_t) -> i32 {
    var s: i32 = 0;
    s += vst1_lane_bf16(p, a4, 0);
    s += vst1_lane_bf16(p, a4, 3);
    s += vst1_lane_bf16(p, a4, -1);
    s += vst1_lane_bf16(p, a4, 4);
    s += vst1q_lane_bf16(p, a8, 0);
    s += vst1q_lane_bf16(p, a8, 7);
    s += vst1q_lane_bf16(p, a8, -1);
    s += vst1q_lane_bf16(p, a8, 8);
    s += vst2_lane_bf16(p, a4x2, 0);
    s += vst2_lane_bf16(p, a4x2, 3);
    s += vst2_lane_bf16(p, a4x2, -1);
    s += vst2_lane_bf16(p, a4x2, 4);
    s += vst2q_lane_bf16(p, a8x2, 0);
    s += vst2q_lane_bf16(p, a8x2, 7);
    s += vst2q_lane_bf16(p, a8x2, -1);
    s += vst2q_lane_bf16(p, a8x2, 8);
    s += vst3_lane_bf16(p, a4x3, 0);
    s += vst3_lane_bf16(p, a4x3, 3);
    s += vst3_lane_bf16(p, a4x3, -1);
    s += vst3_lane_bf16(p, a4x3, 4);
    s += vst3q_lane_bf16(p, a8x3, 0);
    s += vst3q_lane_bf16(p, a8x3, 7);
    s += vst3q_lane_bf16(p, a8x3, -1);
    s += vst3q_lane_bf16(p, a8x3, 8);
    s += vst4_lane_bf16(p, a4x4, 0);
    s += vst4_lane_bf16(p, a4x4, 3);
    s += vst4_lane_bf16(p, a4x4, -1);
    s += vst4_lane_bf16(p, a4x4, 4);
    s += vst4q_lane_bf16(p, a8x4, 0);
    s += vst4q_lane_bf16(p, a8x4, 7);
    s += vst4q_lane_bf16(p, a8x4, -1);
    s += vst4q_lane_bf16(p, a8x4, 8);
    return s;
}

fn test_dot_product_f32(a8: bfloat16x8_t, a4: bfloat16x4_t, f2: float32x2_t, f4: float32x4_t) -> i32 {
    var s: i32 = 0;
    s += vbfdot_lane_f32(f2, a4, a4, 0);
    s += vbfdot_lane_f32(f2, a4, a4, 1);
    s += vbfdot_lane_f32(f2, a4, a4, -1);
    s += vbfdot_lane_f32(f2, a4, a4, 2);
    s += vbfdotq_laneq_f32(f4, a8, a8, 0);
    s += vbfdotq_laneq_f32(f4, a8, a8, 3);
    s += vbfdotq_laneq_f32(f4, a8, a8, -1);
    s += vbfdotq_laneq_f32(f4, a8, a8, 4);
    s += vbfdot_laneq_f32(f2, a4, a8, 0);
    s += vbfdot_laneq_f32(f2, a4, a8, 3);
    s += vbfdot_laneq_f32(f2, a4, a8, -1);
    s += vbfdot_laneq_f32(f2, a4, a8, 4);
    s += vbfdotq_lane_f32(f4, a8, a4, 0);
    s += vbfdotq_lane_f32(f4, a8, a4, 1);
    s += vbfdotq_lane_f32(f4, a8, a4, -1);
    s += vbfdotq_lane_f32(f4, a8, a4, 2);
    return s;
}

fn test_vector_multiply_accumulate_by_scalar_f32(a8: bfloat16x8_t, a4: bfloat16x4_t, f4: float32x4_t) -> i32 {
    var s: i32 = 0;
    s += vbfmlalbq_lane_f32(f4, a8, a4, 0);
    s += vbfmlalbq_lane_f32(f4, a8, a4, 3);
    s += vbfmlalbq_lane_f32(f4, a8, a4, -1);
    s += vbfmlalbq_lane_f32(f4, a8, a4, 4);
    s += vbfmlalbq_laneq_f32(f4, a8, a8, 0);
    s += vbfmlalbq_laneq_f32(f4, a8, a8, 7);
    s += vbfmlalbq_laneq_f32(f4, a8, a8, -1);
    s += vbfmlalbq_laneq_f32(f4, a8, a8, 8);
    s += vbfmlaltq_lane_f32(f4, a8, a4, 0);
    s += vbfmlaltq_lane_f32(f4, a8, a4, 3);
    s += vbfmlaltq_lane_f32(f4, a8, a4, -1);
    s += vbfmlaltq_lane_f32(f4, a8, a4, 4);
    s += vbfmlaltq_laneq_f32(f4, a8, a8, 0);
    s += vbfmlaltq_laneq_f32(f4, a8, a8, 7);
    s += vbfmlaltq_laneq_f32(f4, a8, a8, -1);
    s += vbfmlaltq_laneq_f32(f4, a8, a8, 8);
    return s;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var a8: bfloat16x8_t = 0;
    var a4: bfloat16x4_t = 0;
    var a1: bfloat16_t = 0;
    var a4x4: bfloat16x4x4_t = 0;
    var a8x4: bfloat16x8x4_t = 0;
    var a4x3: bfloat16x4x3_t = 0;
    var p: i32 = 0;
    var a8x3: bfloat16x8x3_t = 0;
    var a4x2: bfloat16x4x2_t = 0;
    var a8x2: bfloat16x8x2_t = 0;
    var f2: float32x2_t = 0;
    var f4: float32x4_t = 0;
    if (test_set_all_lanes_to_the_same_value_bf16(a8, a4) != 12) { bad += 1; }
    if (test_split_vectors_bf16(a8, a4) != 4) { bad += 1; }
    if (test_set_vector_lane_bf16(a8, a4, a1) != 4) { bad += 1; }
    if (test_copy_vector_lane_bf16(a8, a4) != 12) { bad += 1; }
    if (test_load_bf16(a8, a4, a4x4, a8x4, a4x3, p, a8x3, a4x2, a8x2) != 16) { bad += 1; }
    if (test_store_bf16(a8, a4, a4x4, a8x4, a4x3, p, a8x3, a4x2, a8x2) != 16) { bad += 1; }
    if (test_dot_product_f32(a8, a4, f2, f4) != 8) { bad += 1; }
    if (test_vector_multiply_accumulate_by_scalar_f32(a8, a4, f4) != 8) { bad += 1; }
    return bad;
}
