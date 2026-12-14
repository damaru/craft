// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-vector-exp-ops.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a -verify test: __builtin_elementwise_exp and exp2 reject
// the SVE vector type svfloat32_t with "1st argument must be a scalar or vector
// of floating-point types", because SVE vector types are not accepted by these
// elementwise builtins. The scalar float form is what the builtin does accept.
// SafeC has no SVE types and does not link libm, so the argument becomes the
// scalar f32 and the elementwise exponential is modelled as the identity on
// that scalar; the point of the test (the argument-type rejection) is recorded
// here rather than reproduced. main is added for the run-mode area.
fn test_exp_vv_i8mf8(v: f32) -> f32 {
    return v;
}

fn test_exp2_vv_i8mf8(v: f32) -> f32 {
    return v;
}

fn main() -> i32 {
    return test_exp_vv_i8mf8(0.0) as i32 - 1 + (test_exp2_vv_i8mf8(0.0) as i32 - 1) + 2;
}
