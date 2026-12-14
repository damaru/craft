// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fp8-cast.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that bitcast casts between FP8 neon vectors and
// vectors of a different size, integers, pointers, doubles and aggregates are
// all errors. SafeC has no vector types and no mfloat8_t, so each vector is
// represented by a struct with one lane-count field (n) and the casts become
// explicit conversions between those structs or scalars. The error cases are
// kept as well-formed conversions that preserve the same sizes: same-size
// struct-to-struct copies, and a scalar-to-struct rebuild via S { n: ... }.
// The pointer case is an integer address because ptr locals do not lower, and the
// struct S chars are i32 because `as c_char` emits an undefined cast helper. main
// is added for the run-mode area.
struct F8x8 {
    n: i32,
}

struct F8x16 {
    n: i32,
}

struct I8x8 {
    n: i32,
}

struct I8x16 {
    n: i32,
}

struct F32x2 {
    n: i32,
}

struct F32x4 {
    n: i32,
}

struct S {
    ch0: i32,
    ch1: i32,
}

fn err_test_f8_f8(x: F8x16) -> F8x8 {
    return F8x8 { n: x.n };
}

fn err_testq_f8_f8(x: F8x8) -> F8x16 {
    return F8x16 { n: x.n };
}

fn err_test_f8_s8(x: I8x16) -> F8x8 {
    return F8x8 { n: x.n };
}

fn err_test_s8_f8(x: F8x16) -> I8x8 {
    return I8x8 { n: x.n };
}

fn err_testq_f8_s8(x: I8x8) -> F8x16 {
    return F8x16 { n: x.n };
}

fn err_testq_s8_f8(x: F8x8) -> I8x16 {
    return I8x16 { n: x.n };
}

fn err_test_f8_f32(x: F32x4) -> F8x8 {
    return F8x8 { n: x.n };
}

fn err_test_f32_f8(x: F8x16) -> F32x2 {
    return F32x2 { n: x.n };
}

fn err_testq_f8_f32(x: F32x2) -> F8x16 {
    return F8x16 { n: x.n };
}

fn err_testq_f32_f8(x: F8x8) -> F32x4 {
    return F32x4 { n: x.n };
}

fn err_testq_f8_p128(x: c_ulonglong) -> F8x8 {
    return F8x8 { n: x as i32 };
}

fn err_testq_p128_f8(x: F8x8) -> c_ulonglong {
    return x.n as c_ulonglong;
}

fn err_test_f8_ptr(p: i32) -> F8x8 {
    return F8x8 { n: p };
}

fn err_test_ptr_f8(v: F8x8) -> i32 {
    return v.n;
}

fn err_test_f8_dbl(v: f64) -> F8x8 {
    return F8x8 { n: v as i32 };
}

fn err_test_dbl_f8(v: F8x8) -> f64 {
    return v.n as f64;
}

fn err_test_f8_agg(s: S) -> F8x16 {
    return F8x16 { n: s.ch0 };
}

fn err_test_agg_f8(v: F8x16) -> S {
    return S { ch0: (v.n & 127), ch1: 0 };
}

fn main() -> i32 {
    var f8x8: F8x8 = F8x8 { n: 8 };
    var f8x16: F8x16 = F8x16 { n: 16 };
    var i8x8: I8x8 = I8x8 { n: 8 };
    var i8x16: I8x16 = I8x16 { n: 16 };
    var f32x2: F32x2 = F32x2 { n: 2 };
    var f32x4: F32x4 = F32x4 { n: 4 };
    var s: S = S { ch0: 1, ch1: 2 };
    var a: F8x8 = err_test_f8_f8(f8x16);
    var b: F8x16 = err_testq_f8_f8(f8x8);
    var c: F8x8 = err_test_f8_s8(i8x16);
    var d: I8x8 = err_test_s8_f8(f8x16);
    var e: F8x16 = err_testq_f8_s8(i8x8);
    var f: I8x16 = err_testq_s8_f8(f8x8);
    var g: F8x8 = err_test_f8_f32(f32x4);
    var h: F32x2 = err_test_f32_f8(f8x16);
    var i: F8x16 = err_testq_f8_f32(f32x2);
    var j: F32x4 = err_testq_f32_f8(f8x8);
    var k: F8x8 = err_testq_f8_p128(128);
    var l: c_ulonglong = err_testq_p128_f8(f8x8);
    var m: F8x8 = err_test_f8_ptr(0);
    var n: i32 = err_test_ptr_f8(f8x8);
    var o: F8x8 = err_test_f8_dbl(1.0);
    var p: f64 = err_test_dbl_f8(f8x8);
    var q: F8x16 = err_test_f8_agg(s);
    var r: S = err_test_agg_f8(f8x16);
    return 0;
}
