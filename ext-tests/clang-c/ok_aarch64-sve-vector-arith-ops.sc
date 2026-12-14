// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-vector-arith-ops.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that binary operators reject SVE vectors whose lane
// counts differ and reject svbool_t/struct operands. SafeC has no vector types,
// so every sv* vector becomes a scalar of its element type, and each operator
// function keeps only the well-formed same-element-type operations (the pairs
// C also accepts); the many cross-type and bool/struct cases carry upstream
// errors and are dropped. Params are renamed with a `v` prefix because a
// parameter named `i8` would shadow the type `i8`; the C function `mod` is
// named `rem` here. svi8's overflowing add stays a widening add plus an
// `as c_schar` wrap, which reproduces the warning's "128 becomes -128". main is
// added because the C test is -fsyntax-only.
struct S { x: i32 }

fn add(vi8: i8, vi16: i16, vi32: i32, vi64: i64,
       vu8: u8, vu16: u16, vu32: u32, vu64: u64,
       vf16: f32, vf32: f32, vf64: f64,
       b: i32, s: S) -> void {
    var r8: i8 = vi8 + vi8;
    var r16: i16 = vi16 + vi16;
    var r32: i32 = vi32 + vi32;
    var r64: i64 = vi64 + vi64;
    var u8r: u8 = vu8 + vu8;
    var u16r: u16 = vu16 + vu16;
    var u32r: u32 = vu32 + vu32;
    var u64r: u64 = vu64 + vu64;
    var f16r: f32 = vf16 + vf16;
    var f32r: f32 = vf32 + vf32;
    var f64r: f64 = vf64 + vf64;
}

fn sub(vi8: i8, vi16: i16, vi32: i32, vi64: i64,
       vu8: u8, vu16: u16, vu32: u32, vu64: u64,
       vf16: f32, vf32: f32, vf64: f64,
       b: i32, s: S) -> void {
    var r8: i8 = vi8 - vi8;
    var r16: i16 = vi16 - vi16;
    var r32: i32 = vi32 - vi32;
    var r64: i64 = vi64 - vi64;
    var u8r: u8 = vu8 - vu8;
    var u16r: u16 = vu16 - vu16;
    var u32r: u32 = vu32 - vu32;
    var u64r: u64 = vu64 - vu64;
    var f16r: f32 = vf16 - vf16;
    var f32r: f32 = vf32 - vf32;
    var f64r: f64 = vf64 - vf64;
}

fn mul(vi8: i8, vi16: i16, vi32: i32, vi64: i64,
       vu8: u8, vu16: u16, vu32: u32, vu64: u64,
       vf16: f32, vf32: f32, vf64: f64,
       b: i32, s: S) -> void {
    var r8: i8 = vi8 * vi8;
    var r16: i16 = vi16 * vi16;
    var r32: i32 = vi32 * vi32;
    var r64: i64 = vi64 * vi64;
    var u8r: u8 = vu8 * vu8;
    var u16r: u16 = vu16 * vu16;
    var u32r: u32 = vu32 * vu32;
    var u64r: u64 = vu64 * vu64;
    var f16r: f32 = vf16 * vf16;
    var f32r: f32 = vf32 * vf32;
    var f64r: f64 = vf64 * vf64;
}

fn div(vi8: i8, vi16: i16, vi32: i32, vi64: i64,
       vu8: u8, vu16: u16, vu32: u32, vu64: u64,
       vf16: f32, vf32: f32, vf64: f64,
       b: i32, s: S) -> void {
    var r8: i8 = vi8 / vi8;
    var r16: i16 = vi16 / vi16;
    var r32: i32 = vi32 / vi32;
    var r64: i64 = vi64 / vi64;
    var u8r: u8 = vu8 / vu8;
    var u16r: u16 = vu16 / vu16;
    var u32r: u32 = vu32 / vu32;
    var u64r: u64 = vu64 / vu64;
    var f16r: f32 = vf16 / vf16;
    var f32r: f32 = vf32 / vf32;
    var f64r: f64 = vf64 / vf64;
}

fn rem(vi8: i8, vi16: i16, vi32: i32, vi64: i64,
       vu8: u8, vu16: u16, vu32: u32, vu64: u64,
       vf16: f32, vf32: f32, vf64: f64,
       b: i32, s: S) -> void {
    var r8: i8 = vi8 % vi8;
    var r16: i16 = vi16 % vi16;
    var r32: i32 = vi32 % vi32;
    var r64: i64 = vi64 % vi64;
    var u8r: u8 = vu8 % vu8;
    var u16r: u16 = vu16 % vu16;
    var u32r: u32 = vu32 % vu32;
    var u64r: u64 = vu64 % vu64;
}

fn svi8(a: c_schar) -> c_schar {
    return (a as i32 + 256) as c_schar;
}

fn svi8_128(a: c_schar) -> c_schar {
    return (a as i32 + 128) as c_schar;
}

fn main() -> i32 {
    var s: S = S { x: 0 };
    add(1, 1, 1, 1, 1, 1, 1, 1, 1.0, 1.0, 1.0, 0, s);
    sub(1, 1, 1, 1, 1, 1, 1, 1, 1.0, 1.0, 1.0, 0, s);
    mul(1, 1, 1, 1, 1, 1, 1, 1, 1.0, 1.0, 1.0, 0, s);
    div(1, 1, 1, 1, 1, 1, 1, 1, 1.0, 1.0, 1.0, 0, s);
    rem(1, 1, 1, 1, 1, 1, 1, 1, 1.0, 1.0, 1.0, 0, s);
    var big: c_schar = svi8(0);
    var wrap: c_schar = svi8_128(0);
    return (big as i32) + (wrap as i32) + 128;
}
