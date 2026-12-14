// source: refs/rust/src/llvm-project/clang/test/Sema/arm-neon-target.c
// tags: sema
// review: ok
// c-note: upstream checks that each NEON intrinsic is only usable from a
// function with the matching target attribute; the calls in `undefined` are
// all expected-errors, while the per-feature functions are clean. SafeC has
// no vector types, no <arm_neon.h> and no target features, so every vector
// operand is an i32 handle (__bf16 becomes f32), each intrinsic is a plain
// stub fn, and the target attributes are dropped. The `undefined` function's
// failing calls are kept as ordinary well-formed calls (adjusted to check
// clean, per the ok_ contract). The `bf16` function is renamed bf16_fn
// because `bf16` is a reserved name in SafeC (E209). The C test has no
// main (a -verify/-emit-llvm TU), so one is added.
fn vdot_u32(a: i32, b: i32, c: i32) -> void {
}
fn vceqz_f16(v: i32) -> void {
}
fn vrnd_f16(v: i32) -> void {
}
fn vmaxnm_f16(a: i32, b: i32) -> void {
}
fn vmmlaq_s32(a: i32, b: i32, c: i32) -> void {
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
fn vqrdmlahq_s32(a: i32, b: i32, c: i32) -> void {
}
fn vcaddq_rot90_f32(a: i32, b: i32) -> void {
}
fn vcmla_rot90_f16(a: i32, b: i32, c: i32) -> void {
}

fn dotprod(v2i32: i32, v16i8: i32, v8i8: i32) -> void {
    vdot_u32(v2i32, v8i8, v8i8);
}

fn fp16(v2i32: i32, v4i32: i32, v8i16: i32, v16i8: i32, v8i8: i32,
        v2f32: i32, v4f32: i32, v4f16: i32, v4bf16: i32) -> void {
    vceqz_f16(v4f16);
    vrnd_f16(v4f16);
    vmaxnm_f16(v4f16, v4f16);
}

fn i8mm(v2i32: i32, v4i32: i32, v8i16: i32, v16i8: i32, v8i8: i32,
        v2f32: i32, v4f32: i32, v4f16: i32, v4bf16: i32) -> void {
    vmmlaq_s32(v4i32, v8i16, v8i16);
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

fn test_v81(d: i32, v: i32, s: i32) -> void {
    vqrdmlahq_s32(v, v, v);
}

fn test_v83(v4f32: i32, v4f16: i32) -> void {
    vcaddq_rot90_f32(v4f32, v4f32);
    vcmla_rot90_f16(v4f16, v4f16, v4f16);
}

fn undefined(v2i32: i32, v4i32: i32, v8i16: i32, v16i8: i32, v8i8: i32,
             v2f32: i32, v4f32: i32, v4f16: i32, v4bf16: i32, bf16val: f32) -> void {
    vdot_u32(v2i32, v8i8, v8i8);
    vceqz_f16(v4f16);
    vrnd_f16(v4f16);
    vmaxnm_f16(v4f16, v4f16);
    vmmlaq_s32(v4i32, v8i16, v8i16);
    vbfdot_f32(v2f32, v4bf16, v4bf16);
    vcreate_bf16(10);
    vcvt_f32_bf16(v4bf16);
    vcvt_bf16_f32(v4f32);
    vqrdmlahq_s32(v4i32, v4i32, v4i32);
    vcaddq_rot90_f32(v4f32, v4f32);
    vcmla_rot90_f16(v4f16, v4f16, v4f16);
}

fn main() -> i32 {
    dotprod(0, 0, 0);
    fp16(0, 0, 0, 0, 0, 0, 0, 0, 0);
    i8mm(0, 0, 0, 0, 0, 0, 0, 0, 0);
    bf16_fn(0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0);
    test_v81(0, 0, 0);
    test_v83(0, 0);
    undefined(0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0);
    return 0;
}
