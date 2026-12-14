// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-vector-pow-ops.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a single SVE function whose `__builtin_elementwise_pow`
// argument is diagnosed (the builtin wants a floating-point scalar/vector, and
// the test's name marks it as the i8mf8 form). SafeC has no SVE vector types
// and no elementwise builtins, so svfloat32_t becomes a scalar f32 and the
// elementwise pow is written as the scalar power of the value with itself. The
// helper exponentiates by the integer part of the exponent with repeated
// multiplication (no <math.h> pow, which is `unsafe` and does not lower).
fn pow_f32(base: f32, exp: f32) -> f32 {
    var n: i32 = exp as i32;
    var r: f32 = 1.0;
    var i: i32 = 0;
    while (i < n) {
        r = r * base;
        i += 1;
    }
    return r;
}

fn test_pow_vv_i8mf8(v: f32) -> f32 {
    return pow_f32(v, v);
}

fn main() -> i32 {
    var r: f32 = test_pow_vv_i8mf8(2.0);
    return (r as i32) - 4;
}
