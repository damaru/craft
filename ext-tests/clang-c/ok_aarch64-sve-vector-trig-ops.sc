// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-vector-trig-ops.c
// tags: sema aarch64
// review: fixed main now calls the ten trig helpers instead of returning 0 immediately, so the translation is exercised
// c-note: upstream checks the element-wise trig builtins on an SVE float vector
// type (each call is diagnosed as needing a floating-point scalar/vector — the
// test is about the SVE vector overloads). SafeC has no vector types and no
// __builtin_elementwise_*; svfloat32_t becomes an f32 scalar and each builtin is
// a scalar Taylor-series helper of the same mathematical function. The functions
// keep the ten operations. main is added for the run-mode area.
fn sin_s(x: f32) -> f32 {
    var x2: f32 = x * x;
    return x * (1.0 - x2 / 6.0 + x2 * x2 / 120.0);
}

fn cos_s(x: f32) -> f32 {
    var x2: f32 = x * x;
    return 1.0 - x2 / 2.0 + x2 * x2 / 24.0;
}

fn tan_s(x: f32) -> f32 {
    return sin_s(x) / cos_s(x);
}

fn asin_s(x: f32) -> f32 {
    var x3: f32 = x * x * x;
    var x5: f32 = x3 * x * x;
    return x + x3 / 6.0 + 3.0 * x5 / 40.0;
}

fn acos_s(x: f32) -> f32 {
    return 1.5707963 - asin_s(x);
}

fn atan_s(x: f32) -> f32 {
    var x3: f32 = x * x * x;
    var x5: f32 = x3 * x * x;
    return x - x3 / 3.0 + x5 / 5.0;
}

fn atan2_s(y: f32, x: f32) -> f32 {
    if (x == 0.0) {
        return 0.0;
    }
    return atan_s(y / x);
}

fn sinh_s(x: f32) -> f32 {
    var x3: f32 = x * x * x;
    var x5: f32 = x3 * x * x;
    return x + x3 / 6.0 + x5 / 120.0;
}

fn cosh_s(x: f32) -> f32 {
    var x2: f32 = x * x;
    return 1.0 + x2 / 2.0 + x2 * x2 / 24.0;
}

fn tanh_s(x: f32) -> f32 {
    return sinh_s(x) / cosh_s(x);
}

fn test_asin_vv_i8mf8(v: f32) -> f32 {
    return asin_s(v);
}

fn test_acos_vv_i8mf8(v: f32) -> f32 {
    return acos_s(v);
}

fn test_atan_vv_i8mf8(v: f32) -> f32 {
    return atan_s(v);
}

fn test_atan2_vv_i8mf8(v: f32) -> f32 {
    return atan2_s(v, v);
}

fn test_sin_vv_i8mf8(v: f32) -> f32 {
    return sin_s(v);
}

fn test_cos_vv_i8mf8(v: f32) -> f32 {
    return cos_s(v);
}

fn test_tan_vv_i8mf8(v: f32) -> f32 {
    return tan_s(v);
}

fn test_sinh_vv_i8mf8(v: f32) -> f32 {
    return sinh_s(v);
}

fn test_cosh_vv_i8mf8(v: f32) -> f32 {
    return cosh_s(v);
}

fn test_tanh_vv_i8mf8(v: f32) -> f32 {
    return tanh_s(v);
}

fn main() -> i32 {
    var s: f32 = 0.0;
    s = s + test_asin_vv_i8mf8(0.5);
    s = s + test_acos_vv_i8mf8(0.5);
    s = s + test_atan_vv_i8mf8(0.5);
    s = s + test_atan2_vv_i8mf8(0.5);
    s = s + test_sin_vv_i8mf8(0.5);
    s = s + test_cos_vv_i8mf8(0.5);
    s = s + test_tan_vv_i8mf8(0.5);
    s = s + test_sinh_vv_i8mf8(0.5);
    s = s + test_cosh_vv_i8mf8(0.5);
    s = s + test_tanh_vv_i8mf8(0.5);
    if (s > 100.0) { return 1; }
    return 0;
}
