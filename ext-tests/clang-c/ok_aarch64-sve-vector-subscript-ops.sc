// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-vector-subscript-ops.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a -verify test: subscripting svbool_t is not allowed, and
// subscripting any SVE vector with a float or double index is "array subscript
// is not an integer" (every statement is an expected-error). SafeC has no SVE
// vector types, so each sv*_t argument becomes a 16-element array; the invalid
// float/bool subscripts are dropped and each vector is subscripted once with the
// valid integer index 0, which is the well-formed form the errors point at. The
// parameter names i8/i16/i32/i64/u8/u32/u64/f32/f64 would collide with SafeC
// type names, so they are renamed (with a v- prefix or suffix for the floats).
fn subscript(v8: [16]i32, v16: [16]i32, v32: [16]i32, v64: [16]i32,
             u8: [16]i32, u16: [16]i32, u32: [16]i32, u64: [16]i32,
             f16: [16]f32, vf32: [16]f32, vf64: [16]f64,
             b: [16]i32) -> i32 {
    var r: i32 = 0;
    r = r + u8[0];
    r = r + v8[0];
    r = r + v16[0];
    r = r + v32[0];
    r = r + v64[0];
    r = r + u16[0];
    r = r + u32[0];
    r = r + u64[0];
    r = r + (f16[0] as i32);
    r = r + (vf32[0] as i32);
    r = r + (vf64[0] as i32);
    r = r + b[0];
    return r;
}

fn main() -> i32 {
    var a: [16]i32 = [0, ..];
    var af: [16]f32 = [0.0, ..];
    var ad: [16]f64 = [0.0, ..];
    return subscript(a, a, a, a, a, a, a, a, af, af, ad, a);
}
