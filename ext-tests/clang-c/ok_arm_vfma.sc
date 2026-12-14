// source: refs/rust/src/llvm-project/clang/test/Sema/arm_vfma.c
// tags: sema aarch64
// review: fixed replaced the garbled c-note sentence about the stub shape with one that matches the code
// c-note: expected-no-diagnostics upstream (arm_neon vfma/vfmaq/vfms/vfmsq on
// float32x2_t/float32x4_t). SafeC has no NEON vector types or
// fused-multiply-add builtins, so float32x2_t/float32x4_t are f32 scalar
// aliases and each builtin keeps its C name, arity (3) and accumulator
// semantics as a plain fn: vfma_* return a + b*c, vfms_* return a - b*c.
// func keeps the four calls and counts results that differ from its input.
// #include <arm_neon.h> dropped. main added for run mode;
// C test is -fsyntax-only.
type float32x2_t = f32;
type float32x4_t = f32;

fn vfma_f32(a: float32x2_t, b: float32x2_t, c: float32x2_t) -> float32x2_t { return a + b * c; }
fn vfmaq_f32(a: float32x4_t, b: float32x4_t, c: float32x4_t) -> float32x4_t { return a + b * c; }
fn vfms_f32(a: float32x2_t, b: float32x2_t, c: float32x2_t) -> float32x2_t { return a - b * c; }
fn vfmsq_f32(a: float32x4_t, b: float32x4_t, c: float32x4_t) -> float32x4_t { return a - b * c; }

fn func(v2f32: float32x2_t, v4f32: float32x4_t) -> i32 {
    var r: i32 = 0;
    if (vfma_f32(v2f32, v2f32, v2f32) != v2f32) { r += 1; }
    if (vfmaq_f32(v4f32, v4f32, v4f32) != v4f32) { r += 1; }
    if (vfms_f32(v2f32, v2f32, v2f32) != v2f32) { r += 1; }
    if (vfmsq_f32(v4f32, v4f32, v4f32) != v4f32) { r += 1; }
    return r;
}

fn main() -> i32 {
    return func(0.0, 0.0);
}
