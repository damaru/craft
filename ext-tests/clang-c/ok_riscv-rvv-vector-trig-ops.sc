// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-rvv-vector-trig-ops.c
// tags: sema riscv
// review: fixed stale note (atan2 returns the sum of its two arguments, not the first)
// c-note: upstream (-verify) expects one error per function:
// __builtin_elementwise_asin/acos/atan/atan2/sin/cos/tan/sinh/cosh/
// tanh on a vfloat32mf2_t argument reports "1st argument must be a
// scalar or vector of floating-point types". SafeC has no RVV types
// or elementwise builtins, so vfloat32mf2_t is an i32 alias and each
// function keeps its well-formed shape returning its argument
// unchanged (atan2 returns the sum of its two arguments); the ok_ file
// is well formed as instructed. Header dropped; main added (C has none).
type vfloat32mf2_t = i32;

fn test_asin_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }
fn test_acos_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }
fn test_atan_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }
fn test_atan2_vv_i8mf8(v: vfloat32mf2_t, w: vfloat32mf2_t) -> vfloat32mf2_t { return v + w; }
fn test_sin_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }
fn test_cos_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }
fn test_tan_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }
fn test_sinh_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }
fn test_cosh_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }
fn test_tanh_vv_i8mf8(v: vfloat32mf2_t) -> vfloat32mf2_t { return v; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_asin_vv_i8mf8(1) != 1) { bad += 1; }
    if (test_acos_vv_i8mf8(2) != 2) { bad += 1; }
    if (test_atan_vv_i8mf8(3) != 3) { bad += 1; }
    if (test_atan2_vv_i8mf8(3, 4) != 7) { bad += 1; }
    if (test_sin_vv_i8mf8(4) != 4) { bad += 1; }
    if (test_cos_vv_i8mf8(5) != 5) { bad += 1; }
    if (test_tan_vv_i8mf8(6) != 6) { bad += 1; }
    if (test_sinh_vv_i8mf8(7) != 7) { bad += 1; }
    if (test_cosh_vv_i8mf8(8) != 8) { bad += 1; }
    if (test_tanh_vv_i8mf8(9) != 9) { bad += 1; }
    return bad;
}
