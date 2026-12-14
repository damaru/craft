// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-target.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that each neon intrinsic is only usable from a
// function with the matching target attribute; the calls in `undefined` are all
// errors. SafeC has no vector types, no <arm_neon.h> and no target features, so
// every vector operand becomes an i32 handle (poly64 stays c_ulonglong, __bf16
// becomes f32) and each intrinsic is a plain fn that ignores its operands. The
// target attributes are dropped and the per-feature functions keep their names
// and call sequences; the `undefined` function keeps the same failing calls as
// ordinary well-formed calls. main is added for run mode.
fn vdot_u32(a: i32, b: i32, c: i32) -> void {
}
fn vdot_laneq_u32(a: i32, b: i32, c: i32, lane: i32) -> void {
}
fn vceqz_f16(v: i32) -> void {
}
fn vrnd_f16(v: i32) -> void {
}
fn vmaxnm_f16(a: i32, b: i32) -> void {
}
fn vrndi_f16(v: i32) -> void {
}
fn vfmlal_low_f16(acc: i32, a: i32, b: i32) -> void {
}
fn vmmlaq_s32(a: i32, b: i32, c: i32) -> void {
}
fn vusdot_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> void {
}
fn vbfdot_f32(a: i32, b: i32, c: i32) -> void {
}
fn vcreate_bf16(x: i32) -> void {
}
fn vdup_lane_bf16(v: i32, lane: i32) -> void {
}
fn vdup_n_bf16(x: f32) -> void {
}
fn vld1_bf16(p: i32) -> void {
}
fn vcvt_f32_bf16(v: i32) -> void {
}
fn vcvt_bf16_f32(v: i32) -> void {
}
fn vmmlaq_f16(a: i32, b: i32, c: i32) -> void {
}
fn vmmlaq_f32_f16(a: i32, b: i32, c: i32) -> void {
}
fn veorq_u64(a: i32, b: i32) -> i32 {
    return a + b;
}
fn vqrdmlahq_s32(a: i32, b: i32, c: i32) -> void {
}
fn vqrdmlah_laneq_s32(a: i32, b: i32, c: i32, lane: i32) -> void {
}
fn vqrdmlahh_s16(a: i32, b: i32, c: i32) -> void {
}
fn vcaddq_rot90_f32(a: i32, b: i32) -> void {
}
fn vcmla_rot90_f16(a: i32, b: i32, c: i32) -> void {
}
fn vcmlaq_rot270_f64(a: i32, b: i32, c: i32) -> void {
}
fn vrnd32xq_f32(v: i32) -> void {
}
fn vmull_p64(a: c_ulonglong, b: c_ulonglong) -> void {
}
fn vmull_high_p64(a: i32, b: i32) -> void {
}

fn dotprod(v2i32: i32, v16i8: i32, v8i8: i32) -> void {
    vdot_u32(v2i32, v8i8, v8i8);
    vdot_laneq_u32(v2i32, v8i8, v16i8, 1);
}

fn fp16(v2i32: i32, v4i32: i32, v8i16: i32, v16i8: i32, v8i8: i32,
        v2f32: i32, v4f32: i32, v4f16: i32, v4bf16: i32) -> void {
    vceqz_f16(v4f16);
    vrnd_f16(v4f16);
    vmaxnm_f16(v4f16, v4f16);
    vrndi_f16(v4f16);
}

fn fp16fml(v2f32: i32, v4f16: i32) -> void {
    vfmlal_low_f16(v2f32, v4f16, v4f16);
}

fn i8mm(v2i32: i32, v4i32: i32, v8i16: i32, v16i8: i32, v8i8: i32,
        v2f32: i32, v4f32: i32, v4f16: i32, v4bf16: i32) -> void {
    vmmlaq_s32(v4i32, v8i16, v8i16);
    vusdot_laneq_s32(v2i32, v8i8, v8i16, 0);
}

fn bf16_fn(v2i32: i32, v4i32: i32, v8i16: i32, v16i8: i32, v8i8: i32,
        v2f32: i32, v4f32: i32, v4f16: i32, v4bf16: i32, bf16val: f32) -> void {
    vbfdot_f32(v2f32, v4bf16, v4bf16);
    vcreate_bf16(10);
    vdup_lane_bf16(v4bf16, 2);
    vdup_n_bf16(bf16val);
    vld1_bf16(0);
    vcvt_f32_bf16(v4bf16);
    vcvt_bf16_f32(v4f32);
}

fn f16mm(v8f16: i32) -> void {
    vmmlaq_f16(v8f16, v8f16, v8f16);
}

fn f16f32mm(v4f32: i32, v8f16: i32) -> void {
    vmmlaq_f32_f16(v4f32, v8f16, v8f16);
}

fn test_v8(a: i32, b: i32) -> i32 {
    return veorq_u64(a, b);
}

fn test_v81(d: i32, v: i32, s: i32) -> void {
    vqrdmlahq_s32(v, v, v);
    vqrdmlah_laneq_s32(d, d, v, 1);
    vqrdmlahh_s16(1, 1, 1);
}

fn test_v83(v4f32: i32, v4f16: i32, v2f64: i32) -> void {
    vcaddq_rot90_f32(v4f32, v4f32);
    vcmla_rot90_f16(v4f16, v4f16, v4f16);
    vcmlaq_rot270_f64(v2f64, v2f64, v2f64);
}

fn test_v85(v4f32: i32) -> void {
    vrnd32xq_f32(v4f32);
}

fn undefined(v2i32: i32, v4i32: i32, v8i16: i32, v16i8: i32, v8i8: i32,
              v2f32: i32, v4f32: i32, v4f16: i32, v8f16: i32, v2f64: i32,
              v4bf16: i32, bf16val: f32, poly64: c_ulonglong, poly64x2: i32) -> void {
    vdot_u32(v2i32, v8i8, v8i8);
    vdot_laneq_u32(v2i32, v8i8, v16i8, 1);
    vceqz_f16(v4f16);
    vrnd_f16(v4f16);
    vmaxnm_f16(v4f16, v4f16);
    vrndi_f16(v4f16);
    vfmlal_low_f16(v2f32, v4f16, v4f16);
    vmmlaq_s32(v4i32, v8i16, v8i16);
    vusdot_laneq_s32(v2i32, v8i8, v8i16, 0);
    vbfdot_f32(v2f32, v4bf16, v4bf16);
    vcreate_bf16(10);
    vcvt_f32_bf16(v4bf16);
    vcvt_bf16_f32(v4f32);
    vmmlaq_f16(v8f16, v8f16, v8f16);
    vmmlaq_f32_f16(v4f32, v8f16, v8f16);
    vqrdmlahq_s32(v4i32, v4i32, v4i32);
    vqrdmlah_laneq_s32(v2i32, v2i32, v4i32, 1);
    vqrdmlahh_s16(1, 1, 1);
    vcaddq_rot90_f32(v4f32, v4f32);
    vcmla_rot90_f16(v4f16, v4f16, v4f16);
    vcmlaq_rot270_f64(v2f64, v2f64, v2f64);
    vrnd32xq_f32(v4f32);
    vmull_p64(poly64, poly64);
    vmull_high_p64(poly64x2, poly64x2);
}

fn main() -> i32 {
    dotprod(0, 0, 0);
    fp16(0, 0, 0, 0, 0, 0, 0, 0, 0);
    fp16fml(0, 0);
    i8mm(0, 0, 0, 0, 0, 0, 0, 0, 0);
    bf16_fn(0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0);
    f16mm(0);
    f16f32mm(0, 0);
    var r: i32 = test_v8(1, 2);
    test_v81(0, 0, 0);
    test_v83(0, 0, 0);
    test_v85(0);
    undefined(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0, 0, 0);
    return r - 3;
}
